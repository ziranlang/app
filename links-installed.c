/* Copyright (c) 2026, waozi. BSD-3-Clause; see LICENSE.
 * Portable app-link transport. Historical application identity policy belongs
 * to the consumer's sourceForApp callback, never to discovery itself. */
#include <zx.h>

static Value get(Value value, const char *key) {
  return zx_equal(value, zx_undefined()) || zx_equal(value, zx_null())
             ? zx_undefined()
             : zx_get(value, key);
}

static Value at(Value value, int index) {
  return zx_get(value, index);
}

static int missing(Value value) {
  return zx_equal(value, zx_undefined());
}

static int eq(Value value, const char *text) {
  return zx_equal(value, zx(text));
}

static void push(Value array, Value value) {
  zxv_set(array, zx(zx_length(array)), value);
}

static Value parse(Value text) {
  Value result = zxv_json_parse_safe(text);
  return zx_truth(get(result, "ok")) ? get(result, "value") : zx_undefined();
}

static Value codec(const char *name, Value value) {
  if (eq(zx(name), "decodeLinkRead")) {
    return zx_call(zx_import("./links-core.c", "decodeLinkRead"), value);
  }
  if (eq(zx(name), "decodeLinkReceipt")) {
    return zx_call(zx_import("./links-core.c", "decodeLinkReceipt"), value);
  }
  if (eq(zx(name), "encodeLinkEdit")) {
    return zx_call(zx_import("./links-core.c", "encodeLinkEdit"), value);
  }
  if (eq(zx(name), "encodeLinkOpen")) {
    return zx_call(zx_import("./links-core.c", "encodeLinkOpen"), value);
  }
  return zx_undefined();
}

static Value endpoint(const char *name) {
  return get(zx_import("./links-core.c", "linkEndpoints"), name);
}

static Value unavailable(void) {
  return zx_props("status", "unavailable");
}

static Value invoke(Value root, Value app, const char *name, Value request) {
  Value operation = endpoint(name);
  Value envelope =
      zx_props("endpoint", operation, "request", request, "scope", get(root, "scope"));
  return zx_call(zx_import("./installed", "invokeInstalledContract"), app,
                 zx_import("./links-core.c", "linkCapability"),
                 zx_import("./links-core.c", "linkVersion"),
                 zxv_json_stringify(envelope),
                 zx_bool(zx_equal(operation, endpoint("openLink"))));
}

static Value invalid_receipt(void) {
  return zx_props("status", "invalid", "revision", "");
}

static Value edit_poll(Value context, Value args) {
  (void)args;
  if (zx_truth(get(context, "waiting"))) {
    zx_set(context, "waiting", zx_bool(0));
    zx_set(context, "invocation",
           invoke(get(context, "root"), get(get(context, "item"), "app"),
                  "editLinkResult",
                  zxv_json_stringify(zx_props("id", get(context, "id")))));
  }
  Value result = zx_call(get(get(context, "invocation"), "poll"));
  if (eq(get(result, "state"), "pending")) {
    return zx_undefined();
  }
  Value text = get(result, "reply");
  if (!missing(text) && eq(get(parse(text), "status"), "pending")) {
    zx_set(context, "waiting", zx_bool(1));
    return zx_undefined();
  }
  return codec("decodeLinkReceipt", text);
}

static Value remote_edit(Value context, Value args) {
  Value change = at(args, 0), request = codec("encodeLinkEdit", change);
  if (missing(request)) {
    return invalid_receipt();
  }
  Value pending =
      zx_props("root", get(context, "root"), "item", get(context, "item"), "id",
               get(change, "id"), "waiting", zx_bool(0), "invocation",
               invoke(get(context, "root"), get(get(context, "item"), "app"),
                      "editLink", request));
  Value result = edit_poll(pending, zx_array());
  return missing(result) ? zx_props("status", "unavailable", "revision", "", "poll",
                                    zxv_bind(edit_poll, pending))
                         : result;
}

static Value open_poll(Value invocation, Value args) {
  (void)args;
  Value result = zx_call(get(invocation, "poll"));
  if (eq(get(result, "state"), "pending")) {
    return zx_undefined();
  }
  return get(zx_call(zx_import("ziran/rpc/reply.ts", "reply"), get(result, "reply")),
             "status");
}

static Value invalid_open(Value context, Value args) {
  (void)context;
  (void)args;
  return zx("invalid");
}

static Value remote_open(Value context, Value args) {
  Value request = codec("encodeLinkOpen", at(args, 0));
  return zx_props("poll",
                  missing(request)
                      ? zxv_bind(invalid_open, zx_undefined())
                      : zxv_bind(open_poll, invoke(get(context, "root"),
                                                   get(get(context, "item"), "app"),
                                                   "openLink", request)));
}

static Value remote_read(Value item, Value args) {
  (void)args;
  return get(item, "snapshot");
}

static void unregister(Value item) {
  Value release = get(item, "release");
  if (!missing(release)) {
    zx_call(release);
    zx_set(item, "release", zx_undefined());
  }
  zx_set(item, "snapshot", unavailable());
  zx_set(item, "reading", zx_undefined());
}

static Value release_all(Value root, Value args) {
  (void)args;
  Value remote = get(root, "remote");
  for (int i = 0; i < zx_length(remote); i++) {
    unregister(at(remote, i));
  }
  zx_set(root, "remote", zx_array());
  return zx_undefined();
}

static Value refresh(Value root, Value args) {
  (void)args;
  Value found = zx_call(zx_import("./installed", "listInstalledApps"),
                        zx_import("./links-core.c", "linkCapability"),
                        zx_import("./links-core.c", "linkVersion"));
  Value remote = get(root, "remote");
  if (missing(found)) {
    int changed = zx_length(remote) > 0;
    release_all(root, zx_array());
    return zx_bool(changed);
  }
  Value next = zx_array(), previous = zx_object();
  for (int i = 0; i < zx_length(remote); i++) {
    Value item = at(remote, i);
    zxv_set(previous, zxv_concat(zx("$"), get(get(item, "app"), "id")), item);
  }
  for (int i = 0; i < zx_length(found); i++) {
    Value app = at(found, i), key = zxv_concat(zx("$"), get(app, "id")),
          saved = zxv_get(previous, key);
    Value item =
        !missing(saved) && zx_equal(get(get(saved, "app"), "api"), get(app, "api"))
            ? saved
            : zx_props("app", app, "snapshot", unavailable(), "edit", zx_bool(0),
                       "open", zx_bool(0));
    if (zx_equal(item, saved)) {
      zxv_set(previous, key, zx_undefined());
    }
    if (missing(get(item, "describe"))) {
      zx_set(item, "describe", invoke(root, app, "describeLinks", zx("{}")));
    }
    push(next, item);
  }
  int changed = 0;
  for (int i = 0; i < zx_length(remote); i++) {
    Value item = at(remote, i);
    if (!missing(zxv_get(previous, zxv_concat(zx("$"), get(get(item, "app"), "id"))))) {
      unregister(item);
      changed = 1;
    }
  }
  zx_set(root, "remote", next);
  return zx_bool(changed);
}

static Value frame(Value root, Value args) {
  (void)args;
  int changed = 0;
  Value remote = get(root, "remote");
  for (int i = 0; i < zx_length(remote); i++) {
    Value item = at(remote, i), describe = get(item, "describe");
    if (!missing(describe)) {
      Value result = zx_call(get(describe, "poll"));
      if (!eq(get(result, "state"), "pending")) {
        zx_set(item, "describe", zx_undefined());
        Value info = parse(get(result, "reply")), policy = get(root, "sourceForApp");
        Value source =
            missing(policy) ? zx(0) : zx_call(policy, get(get(item, "app"), "id"));
        if (!zx_equal(get(info, "read"), zx_bool(1)) ||
            !zx_equal(get(info, "source"), source)) {
          changed = !missing(get(item, "release")) || changed;
          unregister(item);
        } else {
          Value editing = zx_bool(zx_equal(get(info, "edit"), zx_bool(1))),
                opening = zx_bool(zx_equal(get(info, "open"), zx_bool(1)));
          if (missing(get(item, "release")) || !zx_equal(get(item, "edit"), editing) ||
              !zx_equal(get(item, "open"), opening)) {
            unregister(item);
            zx_set(item, "edit", editing);
            zx_set(item, "open", opening);
            Value context = zx_props("root", root, "item", item);
            Value provider = zx_props(
                "id", get(get(item, "app"), "id"), "source", source, "read",
                zxv_bind(remote_read, item), "edit",
                zx_truth(editing) ? zxv_bind(remote_edit, context) : zx_undefined(),
                "openRemote",
                zx_truth(opening) ? zxv_bind(remote_open, context) : zx_undefined());
            zx_set(item, "release",
                   zx_call(get(get(root, "registry"), "register"), provider));
            changed = 1;
          }
          if (!missing(get(item, "release")) && missing(get(item, "reading"))) {
            zx_set(item, "reading", invoke(root, get(item, "app"), "links", zx("{}")));
          }
        }
      }
    }
    Value reading = get(item, "reading");
    if (!missing(reading)) {
      Value result = zx_call(get(reading, "poll"));
      if (!eq(get(result, "state"), "pending")) {
        zx_set(item, "reading", zx_undefined());
        Value before = get(item, "snapshot"),
              after = codec("decodeLinkRead", get(result, "reply"));
        zx_set(item, "snapshot", after);
        Value before_data = get(before, "data"), after_data = get(after, "data");
        Value before_revision =
            missing(before_data) ? zx("") : get(before_data, "revision");
        Value after_revision =
            missing(after_data) ? zx("") : get(after_data, "revision");
        changed = !zx_equal(get(before, "status"), get(after, "status")) ||
                  !zx_equal(before_revision, after_revision) || changed;
      }
    }
  }
  return zx_bool(changed);
}

static Value installed_links(Value registry, Value scope, Value source_for_app) {
  Value root = zx_props("registry", registry, "scope", scope, "sourceForApp",
                        source_for_app, "remote", zx_array());
  return zx_props("store", get(registry, "store"), "frame", zxv_bind(frame, root),
                  "refresh", zxv_bind(refresh, root), "release",
                  zxv_bind(release_all, root));
}

static Value endpoint_read(Value call, Value args) {
  (void)args;
  return codec("decodeLinkRead", zx_call(call, endpoint("links"), zx("{}")));
}

static Value endpoint_edit(Value call, Value args) {
  Value request = codec("encodeLinkEdit", at(args, 0));
  return missing(request)
             ? invalid_receipt()
             : codec("decodeLinkReceipt", zx_call(call, endpoint("editLink"), request));
}

static Value endpoint_open(Value call, Value args) {
  Value request = codec("encodeLinkOpen", at(args, 0));
  if (missing(request)) {
    return zx("invalid");
  }
  return get(zx_call(zx_import("ziran/rpc/reply.ts", "reply"),
                     zx_call(call, endpoint("openLink"), request)),
             "status");
}

static Value link_store(Value call) {
  return zx_props("read", zxv_bind(endpoint_read, call), "edit",
                  zxv_bind(endpoint_edit, call), "open", zxv_bind(endpoint_open, call));
}

static void zx_module_init(void) {
  zxv_types("./links.types.d.ts");
  zxv_export("installedLinks", zxv_callback(installed_links),
             "(registry: LinkRegistry, scope: { owner: string; node: string }, "
             "sourceForApp?: (id: string) => number) => InstalledLinks");
  zxv_export(
      "linkStore", zxv_callback(link_store),
      "(call: (endpoint: string, request: string) => string | undefined) => LinkStore");
}
