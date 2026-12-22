/* Copyright (c) 2026, waozi. BSD-3-Clause; see LICENSE.
 * Node lifecycle contracts over the existing installed-app service envelope. */
#include <math.h>
#include <zx.h>

enum { PAGE_LIMIT = 256, DEFAULT_LIMIT = 128, TEXT_LIMIT = 512, ANSWER_LIMIT = 262144 };

static Value get(Value value, const char *key) {
  return zx_equal(value, zx_undefined()) || zx_equal(value, zx_null())
             ? zx_undefined()
             : zx_get(value, key);
}

static Value at(Value value, int index) {
  return zx_get(value, index);
}

static int eq(Value value, const char *text) {
  return zx_equal(value, zx(text));
}

static int missing(Value value) {
  return zx_equal(value, zx_undefined());
}

static int object(Value value) {
  return !zx_equal(value, zx_null()) && !zxv_is_array(value) &&
         eq(zxv_typeof(value), "object");
}

static int text(Value value, int maximum) {
  return zxv_is_string(value) && zx_length(value) > 0 && zx_length(value) <= maximum;
}

static Value parse(Value value) {
  Value parsed = zxv_json_parse_safe(value);
  return zx_truth(get(parsed, "ok")) ? get(parsed, "value") : zx_undefined();
}

static Value error(const char *code, const char *message) {
  return zx_props("code", code, "message", message);
}

static Value failure(Value reason) {
  return zx_props("status", "error", "error", reason);
}

static Value invalid(const char *message) {
  return failure(error("invalid", message));
}

static Value guard(Value transport) {
  return zx_props("transport", transport, "error", zx_undefined());
}

/* The installed client already owns the envelope and receipt. Validate its
 * answer before the older client's unavailable sentinel can lose the reason. */
static Value checked_transport(Value context, Value args) {
  Value request = at(args, 0), answer = zx_call(get(context, "transport"), request);
  if (missing(answer)) {
    zx_set(context, "error",
           error("unavailable", "Installed node provider is unavailable"));
    return answer;
  }
  if (!text(answer, ANSWER_LIMIT) || !object(parse(answer))) {
    zx_set(context, "error",
           error("invalid", "Invalid or oversized installed node answer"));
    return zx_undefined();
  }
  Value mode = get(parse(request), "mode");
  if (eq(mode, "start") || eq(mode, "poll")) {
    Value value = parse(answer), state = get(value, "state");
    if ((eq(state, "done") && text(get(value, "reply"), ANSWER_LIMIT)) ||
        (eq(state, "pending") &&
         (eq(mode, "poll") || text(get(value, "invocation"), 128)))) {
      return answer;
    }
    if (eq(state, "unavailable")) {
      zx_set(context, "error",
             error("unavailable", "Installed node invocation is unavailable"));
    } else {
      zx_set(context, "error",
             error("invalid", "Invalid installed node invocation receipt"));
    }
    return zx_undefined();
  }
  return answer;
}

static Value provider_reply(Value context, Value answer) {
  if (!missing(get(context, "error"))) {
    return failure(get(context, "error"));
  }
  if (missing(answer)) {
    return failure(error("unavailable", "Installed node provider is unavailable"));
  }
  if (!text(answer, ANSWER_LIMIT) || !object(parse(answer))) {
    return invalid("Invalid or oversized node reply");
  }
  Value decoded = zx_call(zx_import("ziran/rpc/reply", "reply"), answer);
  Value status = get(decoded, "status");
  if (eq(status, "ok")) {
    if (!object(get(decoded, "data"))) {
      return invalid("Missing node reply data");
    }
    zx_set(decoded, "wire", answer);
    return decoded;
  }
  if (!eq(status, "unavailable") && !eq(status, "conflict") && !eq(status, "invalid")) {
    return invalid("Invalid node reply status");
  }
  Value message = get(parse(answer), "error");
  if (!text(message, 4096)) {
    return invalid("Missing node provider error message");
  }
  return failure(zx_props("code", status, "message", message));
}

static Value request(Value root, const char *operation, Value data) {
  return zxv_json_stringify(
      zx_props("endpoint", zxv_concat(zx("node.v1."), zx(operation)), "scope",
               get(root, "scope"), "request", zxv_json_stringify(data)));
}

static Value invoke(Value root, Value checked, const char *operation, Value data,
                    int foreground) {
  if (foreground) {
    return zx_call(zx_import("./client.c", "zx_app_invoke_contract"),
                   zxv_bind(checked_transport, checked), get(root, "app"),
                   zx("org.ziranlang.app.node"), zx(1), request(root, operation, data),
                   zx_bool(1));
  }
  return zx_call(zx_import("./client.c", "zx_app_request_contract"),
                 zxv_bind(checked_transport, checked), get(root, "app"),
                 zx("org.ziranlang.app.node"), zx(1), request(root, operation, data),
                 zx_bool(0));
}

static Value call(Value root, const char *operation, Value data) {
  if (!missing(get(root, "error"))) {
    return failure(get(root, "error"));
  }
  Value checked = guard(get(root, "transport"));
  return provider_reply(checked, invoke(root, checked, operation, data, 0));
}

static Value revision_result(Value reply) {
  if (!eq(get(reply, "status"), "ok")) {
    return reply;
  }
  Value decoded =
      zx_call(zx_import("ziran/rpc/reply", "revisionReply"), get(reply, "wire"));
  Value revision = get(decoded, "revision");
  return eq(get(decoded, "status"), "ok") && text(revision, TEXT_LIMIT)
             ? zx_props("status", "ok", "revision", revision)
             : invalid("Missing or invalid node revision");
}

static Value revision(Value root, Value args) {
  (void)args;
  return revision_result(call(root, "revision", zx_object()));
}

static int ids_valid(Value ids, int limit) {
  if (!zxv_is_array(ids) || zx_length(ids) > limit) {
    return 0;
  }
  for (int i = 0; i < zx_length(ids); i++) {
    if (!text(at(ids, i), TEXT_LIMIT)) {
      return 0;
    }
  }
  return 1;
}

static Value list(Value root, Value args) {
  Value options = at(args, 0), trashed = get(options, "trashed"),
        cursor = get(options, "cursor"), limit = get(options, "limit");
  if (!object(options) || !eq(zxv_typeof(trashed), "boolean")) {
    return invalid("list.trashed must be a boolean");
  }
  if (missing(limit)) {
    limit = zx(DEFAULT_LIMIT);
  }
  double count = zx_number(limit);
  if (!zxv_is_number(limit) || !isfinite(count) || floor(count) != count || count < 1 ||
      count > PAGE_LIMIT) {
    return invalid("list.limit must be an integer from 1 through 256");
  }
  Value data = zx_props("trashed", trashed, "limit", limit), expected = zx_undefined();
  if (!missing(cursor)) {
    if (!text(cursor, TEXT_LIMIT) || !zx_equal(cursor, get(root, "cursor")) ||
        !zx_equal(trashed, get(root, "trashed"))) {
      return invalid("list.cursor does not match the active page snapshot");
    }
    expected = get(root, "pageRevision");
    zx_set(data, "cursor", cursor);
    zx_set(data, "revision", expected);
  }
  Value reply = call(root, "list", data);
  if (!eq(get(reply, "status"), "ok")) {
    return reply;
  }
  Value page = get(reply, "data"), ids = get(page, "ids"), rev = get(page, "revision"),
        next = get(page, "nextCursor");
  if (!ids_valid(ids, (int)count) || !text(rev, TEXT_LIMIT) ||
      (!missing(next) && !text(next, TEXT_LIMIT))) {
    return invalid("Invalid node page ids, revision or nextCursor");
  }
  if (!missing(expected) && !zx_equal(expected, rev)) {
    zx_set(root, "cursor", zx_undefined());
    return failure(
        error("conflict", "Node revision changed between pages; restart listing"));
  }
  zx_set(root, "pageRevision", rev);
  zx_set(root, "cursor", next);
  zx_set(root, "trashed", trashed);
  Value result = zx_props("status", "ok", "ids", ids, "revision", rev);
  if (!missing(next)) {
    zx_set(result, "nextCursor", next);
  }
  return result;
}

static Value change(Value root, Value args, const char *operation) {
  Value id = at(args, 0), expected = at(args, 1);
  if (!text(id, TEXT_LIMIT) || !text(expected, TEXT_LIMIT)) {
    return invalid("Node id and expectedRevision must be nonempty bounded strings");
  }
  return revision_result(
      call(root, operation, zx_props("id", id, "expectedRevision", expected)));
}

static Value trash(Value root, Value args) {
  return change(root, args, "trash");
}

static Value restore(Value root, Value args) {
  return change(root, args, "restore");
}

static Value pick_poll(Value context, Value args) {
  (void)args;
  if (!missing(get(context, "result"))) {
    return get(context, "result");
  }
  Value checked = get(context, "checked"),
        result = zx_call(get(get(context, "invocation"), "poll"));
  if (missing(get(checked, "error")) && eq(get(result, "state"), "pending")) {
    return zx_props("state", "pending");
  }
  Value reply = provider_reply(checked, get(result, "reply")), final;
  if (!eq(get(reply, "status"), "ok")) {
    final = zx_props("state", "error", "error", get(reply, "error"));
  } else {
    Value data = get(reply, "data"), state = get(data, "state");
    if (eq(state, "cancelled")) {
      final = zx_props("state", "cancelled");
    } else if (eq(state, "done") && ids_valid(get(data, "ids"), PAGE_LIMIT) &&
               text(get(data, "revision"), TEXT_LIMIT)) {
      final = zx_props("state", "done", "ids", get(data, "ids"), "revision",
                       get(data, "revision"));
    } else {
      final = zx_props("state", "error", "error",
                       error("invalid", "Invalid node pick result"));
    }
  }
  zx_set(context, "result", final);
  return final;
}

static Value pick(Value root, Value args) {
  (void)args;
  Value context = zx_object(), checked = guard(get(root, "transport"));
  zx_set(context, "checked", checked);
  if (!missing(get(root, "error"))) {
    zx_set(context, "result", zx_props("state", "error", "error", get(root, "error")));
  } else {
    zx_set(context, "invocation", invoke(root, checked, "pick", zx_object(), 1));
  }
  return zx_props("poll", zxv_bind(pick_poll, context));
}

static Value create(Value transport, Value app, Value scope) {
  Value root =
      zx_props("transport", transport, "app",
               zx_props("id", get(app, "id"), "api", get(app, "api")), "scope",
               zx_props("owner", get(scope, "owner"), "node", get(scope, "node")));
  double api = zx_number(get(app, "api"));
  if (!eq(zxv_typeof(transport), "function") || !object(app) ||
      !text(get(app, "id"), 64) || !zxv_is_number(get(app, "api")) || !isfinite(api) ||
      floor(api) != api || api < 1 || api > 2147483647 || !object(scope) ||
      !text(get(scope, "owner"), TEXT_LIMIT) || !text(get(scope, "node"), TEXT_LIMIT)) {
    zx_set(root, "error",
           error("invalid",
                 "Missing installed provider identity, transport or owner/node scope"));
  }
  return zx_props("revision", zxv_bind(revision, root), "list", zxv_bind(list, root),
                  "trash", zxv_bind(trash, root), "restore", zxv_bind(restore, root),
                  "pick", zxv_bind(pick, root));
}

static void zx_module_init(void) {
  zxv_export("createNodeClient", zxv_callback(create));
}
