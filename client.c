#include <math.h>
#include <ziran_value.h>

enum { DISCOVERY_LIMIT = 128, CONTRACT_LIMIT = 127, INVOCATION_LIMIT = 128 };

static zx_value get(zx_value record, const char *name) {
  return zxv_get(record, zxv_string(name));
}

static void set(zx_value record, const char *name, zx_value value) {
  zxv_set(record, zxv_string(name), value);
}

static int version(zx_value value) {
  if (!zxv_is_number(value)) {
    return 0;
  }
  double number = zxv_as_number(value);
  return number >= 1 && number <= 2147483647 && floor(number) == number;
}

static int bounded_string(zx_value value, int limit) {
  if (!zxv_is_string(value)) {
    return 0;
  }
  double length = zxv_length(value);
  return length > 0 && length <= limit;
}

static int is_object(zx_value value) {
  return !zxv_equal(value, zxv_null()) &&
         zxv_equal(zxv_typeof(value), zxv_string("object"));
}

static zx_value parsed_reply(zx_value reply) {
  if (zxv_equal(reply, zxv_undefined())) {
    return zxv_undefined();
  }
  zx_value parsed = zxv_json_parse_safe(reply);
  return zxv_truth(get(parsed, "ok")) ? get(parsed, "value") : zxv_undefined();
}

static zx_value send(zx_value transport, zx_value record) {
  return zxv_call1(transport, zxv_json_stringify(record));
}

zx_value zx_app_dispatch(zx_value app, zx_value request, zx_value code,
                         zx_value minimum_api, zx_value modes) {
  zx_value mode = get(request, "mode");
  zx_value response = zxv_object();
  if (zxv_equal(mode, get(modes, "identify"))) {
    set(response, "code", code);
    set(response, "identity", get(app, "identity"));
    set(response, "minimumApi", minimum_api);
    return response;
  }
  zx_value language = get(request, "language");
  if (!zxv_equal(language, zxv_undefined()) && zxv_truth(get(app, "locale"))) {
    zxv_call1(get(app, "locale"), language);
  }
  mode = get(request, "mode");
  zx_value reply = zxv_undefined();
  if (zxv_equal(mode, get(modes, "frame"))) {
    reply = zxv_call0(get(app, "frame"));
  } else if (zxv_equal(mode, get(modes, "save"))) {
    int saved = zxv_truth(zxv_call0(get(app, "save")));
    reply = zxv_string(saved ? "saved" : "failed");
  } else if (zxv_equal(mode, get(modes, "back"))) {
    int handled = zxv_truth(zxv_call0(get(app, "back")));
    reply = zxv_string(handled ? "handled" : "unhandled");
  } else if (zxv_equal(mode, get(modes, "command"))) {
    zx_value command = get(request, "command");
    if (!zxv_truth(command)) {
      command = zxv_string("");
    }
    reply = zxv_call1(get(app, "command"), command);
  }
  set(response, "code", zxv_number(0));
  set(response, "reply", reply);
  return response;
}

static zx_value identity(zx_value id, zx_value api) {
  zx_value record = zxv_object();
  set(record, "id", id);
  set(record, "api", api);
  return record;
}

zx_value zx_app_launchers(zx_value transport, zx_value packages) {
  zx_value request = zxv_object();
  set(request, "mode", zxv_string("launchers"));
  if (!zxv_equal(packages, zxv_undefined())) {
    if (!zxv_is_array(packages)) {
      return zxv_undefined();
    }
    set(request, "packages", packages);
  }
  zx_value reply = parsed_reply(send(transport, request));
  if (!zxv_is_array(reply)) {
    return zxv_undefined();
  }
  for (int i = 0; i < zxv_length(reply); i++) {
    zx_value record = zxv_get(reply, zxv_number(i));
    if (!is_object(record) || !bounded_string(get(record, "packageName"), 255) ||
        !zxv_is_string(get(record, "label"))) {
      return zxv_undefined();
    }
  }
  return reply;
}

zx_value zx_app_launch(zx_value transport, zx_value package_name) {
  if (!bounded_string(package_name, 255)) {
    return zxv_boolean(0);
  }
  zx_value request = zxv_object();
  set(request, "mode", zxv_string("launch"));
  set(request, "packageName", package_name);
  return zxv_boolean(zxv_equal(send(transport, request), zxv_string("ok")));
}

zx_value zx_app_list_installed(zx_value transport, zx_value contract,
                               zx_value revision) {
  if (!bounded_string(contract, CONTRACT_LIMIT) || !version(revision)) {
    return zxv_undefined();
  }
  zx_value request = zxv_object();
  set(request, "discover", contract);
  set(request, "version", revision);
  zx_value reply = parsed_reply(send(transport, request));
  if (!zxv_is_array(reply) || zxv_length(reply) > DISCOVERY_LIMIT) {
    return zxv_undefined();
  }
  int count = (int)zxv_length(reply);
  zx_value records = zxv_array();
  for (int i = 0; i < count; i++) {
    zx_value record = zxv_get(reply, zxv_number(i));
    if (!is_object(record)) {
      return zxv_undefined();
    }
    zx_value id = get(record, "id");
    zx_value api = get(record, "api");
    if (!zxv_is_string(id) || !version(api)) {
      return zxv_undefined();
    }
    zxv_set(records, zxv_number(i), identity(id, api));
  }
  return records;
}

zx_value zx_app_request_installed(zx_value transport, zx_value id, zx_value api,
                                  zx_value request) {
  if (!version(api)) {
    return zxv_undefined();
  }
  zx_value packet = identity(id, api);
  set(packet, "request", request);
  return send(transport, packet);
}

static zx_value request_contract(zx_value transport, zx_value app, zx_value contract,
                                 zx_value revision, zx_value request,
                                 zx_value foreground, int start) {
  zx_value api = get(app, "api");
  if (!version(api) || !version(revision)) {
    return zxv_undefined();
  }
  zx_value packet = zxv_object();
  if (start) {
    set(packet, "mode", zxv_string("start"));
  }
  set(packet, "id", get(app, "id"));
  set(packet, "api", api);
  set(packet, "contract", contract);
  set(packet, "version", revision);
  set(packet, "request", request);
  if (zxv_truth(foreground)) {
    set(packet, "foreground", zxv_boolean(1));
  }
  return send(transport, packet);
}

zx_value zx_app_request_contract(zx_value transport, zx_value app, zx_value contract,
                                 zx_value revision, zx_value request,
                                 zx_value foreground) {
  return request_contract(transport, app, contract, revision, request, foreground, 0);
}

static zx_value status(const char *word) {
  zx_value result = zxv_object();
  set(result, "state", zxv_string(word));
  return result;
}

static void accept(zx_value ticket, zx_value text, int started) {
  set(ticket, "result", status("unavailable"));
  zx_value reply = parsed_reply(text);
  if (!is_object(reply)) {
    return;
  }
  zx_value state = get(reply, "state");
  if (zxv_equal(state, zxv_string("done"))) {
    zx_value message = get(reply, "reply");
    if (zxv_is_string(message)) {
      zx_value result = zxv_object();
      set(result, "state", state);
      set(result, "reply", message);
      set(ticket, "result", result);
    }
  } else if (zxv_equal(state, zxv_string("pending"))) {
    if (started) {
      zx_value invocation = get(reply, "invocation");
      if (bounded_string(invocation, INVOCATION_LIMIT)) {
        set(ticket, "invocation", invocation);
      }
    }
    if (zxv_truth(get(ticket, "invocation"))) {
      set(ticket, "result", status("pending"));
    }
  }
}

static zx_value poll(zx_value ticket, zx_value arguments) {
  (void)arguments;
  zx_value result = get(ticket, "result");
  if (zxv_equal(get(result, "state"), zxv_string("pending"))) {
    zx_value request = zxv_object();
    set(request, "mode", zxv_string("poll"));
    set(request, "invocation", get(ticket, "invocation"));
    accept(ticket, send(get(ticket, "transport"), request), 0);
  }
  return get(ticket, "result");
}

zx_value zx_app_invoke_contract(zx_value transport, zx_value app, zx_value contract,
                                zx_value revision, zx_value request,
                                zx_value foreground) {
  zx_value reply =
      request_contract(transport, app, contract, revision, request, foreground, 1);
  zx_value ticket = zxv_object();
  set(ticket, "transport", transport);
  set(ticket, "invocation", zxv_string(""));
  accept(ticket, reply, 1);
  zx_value handle = zxv_object();
  set(handle, "poll", zxv_bind(poll, ticket));
  return handle;
}

zx_value zx_app_installed_api(zx_value text, zx_value id) {
  zx_value reply = parsed_reply(text);
  if (!is_object(reply) || !zxv_equal(get(reply, "id"), id)) {
    return zxv_undefined();
  }
  zx_value api = get(reply, "api");
  return version(api) ? identity(id, api) : zxv_undefined();
}
