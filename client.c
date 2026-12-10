#include "zx/json.h"
#include "zx/runtime.h"

#include <math.h>

#define FIELD_COUNT(fields) (sizeof(fields) / sizeof((fields)[0]))

enum { DISCOVERY_LIMIT = 128, CONTRACT_LIMIT = 127, INVOCATION_LIMIT = 128 };

static ZxValue get(ZxRuntime *r, ZxValue record, const char *name) {
  return zx_get(r, record, zx_utf8(r, name));
}

static void set(ZxRuntime *r, ZxValue record, const char *name, ZxValue value) {
  zx_set(r, record, zx_utf8(r, name), value);
}

static ZxValue object(ZxRuntime *r, const char *const *names, const ZxValue *values,
                      size_t count) {
  ZxValue record = zx_object(r, NULL, NULL, 0);
  for (size_t i = 0; i < count; i++) {
    set(r, record, names[i], values[i]);
  }
  return record;
}

static int equal(ZxRuntime *r, ZxValue left, ZxValue right) {
  return zx_truth(zx_binary(r, 6, left, right));
}

static int version(ZxValue value) {
  return value.type == ZX_NUMBER && value.number >= 1 && value.number <= 2147483647 &&
         floor(value.number) == value.number;
}

static int bounded_string(ZxValue value, size_t limit) {
  return value.type == ZX_STRING && value.heap->length && value.heap->length <= limit;
}

static int is_object(ZxValue value) {
  return value.type == ZX_OBJECT || value.type == ZX_ARRAY;
}

static ZxValue parsed_reply(ZxRuntime *r, ZxValue reply) {
  if (reply.type == ZX_VOID) {
    return zx_void();
  }
  ZxValue parsed = zx_json_parse(r, reply, 1);
  return zx_truth(get(r, parsed, "ok")) ? get(r, parsed, "value") : zx_void();
}

static ZxValue send(ZxRuntime *r, ZxValue transport, ZxValue record) {
  ZxValue request = zx_json_stringify(r, record);
  return zx_call(r, transport, &request, 1);
}

static ZxValue dispatch(ZxRuntime *r, ZxValue self, const ZxValue *args, size_t count) {
  (void)self;
  if (count != 5) {
    zx_error("app.dispatch expects five arguments");
  }
  ZxValue app = args[0], request = args[1], modes = args[4];
  ZxValue mode = get(r, request, "mode");
  if (equal(r, mode, get(r, modes, "identify"))) {
    const char *names[] = {"code", "identity", "minimumApi"};
    const ZxValue values[] = {args[2], get(r, app, "identity"), args[3]};
    return object(r, names, values, FIELD_COUNT(names));
  }
  ZxValue language = get(r, request, "language");
  if (language.type != ZX_VOID && zx_truth(get(r, app, "locale"))) {
    zx_call(r, get(r, app, "locale"), &language, 1);
  }
  mode = get(r, request, "mode");
  ZxValue reply = zx_void();
  if (equal(r, mode, get(r, modes, "frame"))) {
    reply = zx_call(r, get(r, app, "frame"), NULL, 0);
  } else if (equal(r, mode, get(r, modes, "save"))) {
    int saved = zx_truth(zx_call(r, get(r, app, "save"), NULL, 0));
    reply = zx_utf8(r, saved ? "saved" : "failed");
  } else if (equal(r, mode, get(r, modes, "back"))) {
    int handled = zx_truth(zx_call(r, get(r, app, "back"), NULL, 0));
    reply = zx_utf8(r, handled ? "handled" : "unhandled");
  } else if (equal(r, mode, get(r, modes, "command"))) {
    ZxValue command = get(r, request, "command");
    if (!zx_truth(command)) {
      command = zx_utf8(r, "");
    }
    reply = zx_call(r, get(r, app, "command"), &command, 1);
  }
  const char *names[] = {"code", "reply"};
  const ZxValue values[] = {zx_number(0), reply};
  return object(r, names, values, FIELD_COUNT(names));
}

static ZxValue identity(ZxRuntime *r, ZxValue id, ZxValue api) {
  const char *names[] = {"id", "api"};
  const ZxValue values[] = {id, api};
  return object(r, names, values, FIELD_COUNT(names));
}

static ZxValue list_installed(ZxRuntime *r, ZxValue self, const ZxValue *args,
                              size_t count) {
  (void)self;
  if (count != 3 || !bounded_string(args[1], CONTRACT_LIMIT) || !version(args[2])) {
    return zx_void();
  }
  const char *names[] = {"discover", "version"};
  const ZxValue values[] = {args[1], args[2]};
  ZxValue reply =
      parsed_reply(r, send(r, args[0], object(r, names, values, FIELD_COUNT(names))));
  if (reply.type != ZX_ARRAY || reply.heap->length > DISCOVERY_LIMIT) {
    return zx_void();
  }
  ZxValue records[DISCOVERY_LIMIT];
  for (size_t i = 0; i < reply.heap->length; i++) {
    ZxValue record = reply.heap->items[i];
    if (!is_object(record)) {
      return zx_void();
    }
    ZxValue id = get(r, record, "id");
    ZxValue api = get(r, record, "api");
    if (id.type != ZX_STRING || !version(api)) {
      return zx_void();
    }
    records[i] = identity(r, id, api);
  }
  return zx_array(r, records, reply.heap->length);
}

static ZxValue request_app(ZxRuntime *r, ZxValue self, const ZxValue *args,
                           size_t count) {
  (void)self;
  if (count != 4 || !version(args[2])) {
    return zx_void();
  }
  const char *names[] = {"id", "api", "request"};
  return send(r, args[0], object(r, names, args + 1, FIELD_COUNT(names)));
}

static ZxValue request_contract(ZxRuntime *r, const ZxValue *args, int start) {
  ZxValue api = get(r, args[1], "api");
  if (!version(api) || !version(args[3])) {
    return zx_void();
  }
  const char *names[] = {"mode",    "id",      "api",       "contract",
                         "version", "request", "foreground"};
  const ZxValue values[] = {start ? zx_utf8(r, "start") : zx_void(),
                            get(r, args[1], "id"),
                            api,
                            args[2],
                            args[3],
                            args[4],
                            zx_truth(args[5]) ? zx_boolean(1) : zx_void()};
  return send(r, args[0], object(r, names, values, FIELD_COUNT(names)));
}

static ZxValue call_contract(ZxRuntime *r, ZxValue self, const ZxValue *args,
                             size_t count) {
  (void)self;
  return count == 6 ? request_contract(r, args, 0) : zx_void();
}

static ZxValue status(ZxRuntime *r, const char *word) {
  ZxValue state = zx_utf8(r, word);
  return object(r, (const char *[]){"state"}, &state, 1);
}

static void accept(ZxRuntime *r, ZxValue ticket, ZxValue text, int started) {
  set(r, ticket, "result", status(r, "unavailable"));
  ZxValue reply = parsed_reply(r, text);
  if (!is_object(reply)) {
    return;
  }
  ZxValue state = get(r, reply, "state");
  if (equal(r, state, zx_utf8(r, "done"))) {
    ZxValue message = get(r, reply, "reply");
    if (message.type == ZX_STRING) {
      const char *names[] = {"state", "reply"};
      const ZxValue values[] = {state, message};
      set(r, ticket, "result", object(r, names, values, FIELD_COUNT(names)));
    }
  } else if (equal(r, state, zx_utf8(r, "pending"))) {
    if (started) {
      ZxValue invocation = get(r, reply, "invocation");
      if (bounded_string(invocation, INVOCATION_LIMIT)) {
        set(r, ticket, "invocation", invocation);
      }
    }
    if (zx_truth(get(r, ticket, "invocation"))) {
      set(r, ticket, "result", status(r, "pending"));
    }
  }
}

static ZxValue poll(ZxRuntime *r, ZxValue self, const ZxValue *args, size_t count) {
  (void)args;
  (void)count;
  ZxValue ticket = self.heap->items[0], transport = self.heap->items[1];
  ZxValue result = get(r, ticket, "result");
  if (equal(r, get(r, result, "state"), zx_utf8(r, "pending"))) {
    const char *names[] = {"mode", "invocation"};
    const ZxValue values[] = {zx_utf8(r, "poll"), get(r, ticket, "invocation")};
    ZxValue request = object(r, names, values, FIELD_COUNT(names));
    accept(r, ticket, send(r, transport, request), 0);
  }
  return get(r, ticket, "result");
}

static ZxValue invoke_contract(ZxRuntime *r, ZxValue self, const ZxValue *args,
                               size_t count) {
  (void)self;
  if (count != 6) {
    zx_error("app.invokeContract expects six arguments");
  }
  ZxValue reply = request_contract(r, args, 1);
  const char *names[] = {"result", "invocation"};
  const ZxValue values[] = {status(r, "unavailable"), zx_utf8(r, "")};
  ZxValue ticket = object(r, names, values, FIELD_COUNT(names));
  accept(r, ticket, reply, 1);
  ZxValue captures[] = {ticket, args[0]};
  ZxValue handle = zx_native_closure(r, poll, captures, FIELD_COUNT(captures));
  return object(r, (const char *[]){"poll"}, &handle, 1);
}

static ZxValue installed_api(ZxRuntime *r, ZxValue self, const ZxValue *args,
                             size_t count) {
  (void)self;
  if (count != 2) {
    return zx_void();
  }
  ZxValue reply = parsed_reply(r, args[0]);
  if (!is_object(reply) || !equal(r, get(r, reply, "id"), args[1])) {
    return zx_void();
  }
  ZxValue api = get(r, reply, "api");
  return version(api) ? identity(r, args[1], api) : zx_void();
}

void zx_app_register(ZxRuntime *r, void *host) {
  (void)host;
  zx_register_native(r, "app.dispatch", dispatch);
  zx_register_native(r, "app.listInstalled", list_installed);
  zx_register_native(r, "app.requestInstalled", request_app);
  zx_register_native(r, "app.requestContract", call_contract);
  zx_register_native(r, "app.invokeContract", invoke_contract);
  zx_register_native(r, "app.installedApi", installed_api);
}
