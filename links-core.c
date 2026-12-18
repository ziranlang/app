/* Copyright (c) 2026, waozi. BSD-3-Clause; see LICENSE.
 * Port of Habits links v1. Legacy identifiers are stable wire bytes. */
#include <math.h>
#include <zx.h>

static Value get(Value v, const char *k) {
  return zx_equal(v, zx_undefined()) || zx_equal(v, zx_null()) ? zx_undefined()
                                                               : zx_get(v, k);
}

static int undef(Value v) {
  return zx_equal(v, zx_undefined());
}

static int eq(Value v, const char *s) {
  return zx_equal(v, zx(s));
}

static int object(Value v) {
  return !zx_equal(v, zx_null()) && !zxv_is_array(v) && eq(zxv_typeof(v), "object");
}

static int boolean(Value v) {
  return eq(zxv_typeof(v), "boolean");
}

static Value at(Value v, int n) {
  return zx_get(v, n);
}

static void push(Value v, Value x) {
  zxv_set(v, zx(zx_length(v)), x);
}

static Value parse(Value text) {
  Value p = zxv_json_parse_safe(text);
  return zx_truth(get(p, "ok")) ? get(p, "value") : zx_undefined();
}

static Value status(const char *s) {
  return zx_props("status", s);
}

static Value result(const char *s, Value revision) {
  return zx_props("status", s, "revision", revision);
}

static Value copy(Value v) {
  Value r = zx_object(), keys = zxv_keys(v);
  for (int i = 0; i < zx_length(keys); i++) {
    Value k = at(keys, i);
    zxv_set(r, k, zxv_get(v, k));
  }
  return r;
}

static int integer(Value v, int small) {
  double n = zx_number(v);
  return zxv_is_number(v) && floor(n) == n && fabs(n) <= 9007199254740991.0 &&
         (!small || (n >= -2147483648.0 && n <= 2147483647.0));
}

static int name(Value v) {
  if (!zxv_is_string(v) || zx_length(v) < 1 || zx_length(v) > 64) {
    return 0;
  }
  for (int i = 0; i < zx_length(v); i++) {
    double c = zx_char_code(v, i);
    if (!((c >= 97 && c <= 122) || (c >= 48 && c <= 57) || c == 45 || c == 46 ||
          c == 95)) {
      return 0;
    }
  }
  return 1;
}

static Value valid_name(Value v) {
  return zx_bool(name(v));
}

static int fields(Value v, const char **ns, int nn, const char **ss, int sn,
                  int small) {
  if (!object(v)) {
    return 0;
  }
  for (int i = 0; i < nn; i++) {
    if (!integer(get(v, ns[i]), small)) {
      return 0;
    }
  }
  for (int i = 0; i < sn; i++) {
    if (!zxv_is_string(get(v, ss[i]))) {
      return 0;
    }
  }
  return 1;
}

static int links_valid(Value v) {
  if (!object(v) || !zxv_is_string(get(v, "revision")) ||
      !zx_truth(get(v, "revision")) || !zxv_is_array(get(v, "targets")) ||
      !zxv_is_array(get(v, "days"))) {
    return 0;
  }
  const char *tn[] = {"source", "activity", "mask", "icon"},
             *ts[] = {"id", "name", "name_key"};
  Value rows = get(v, "targets");
  for (int i = 0; i < zx_length(rows); i++) {
    Value r = at(rows, i), a = get(r, "app"), view = get(r, "view");
    if (!fields(r, tn, 4, ts, 3, 1) || eq(get(r, "id"), "") ||
        (!undef(a) && (!name(a) || !name(get(r, "id")))) ||
        (!undef(view) && !eq(view, "open") && !eq(view, "rounds") &&
         !eq(view, "duration") && !eq(view, "repetitions"))) {
      return 0;
    }
    const char *bs[] = {"exclusive", "openable", "editable"};
    for (int j = 0; j < 3; j++) {
      if (!undef(get(r, bs[j])) && !boolean(get(r, bs[j]))) {
        return 0;
      }
    }
  }
  const char *dn[] = {"source", "activity", "local_date"}, *ds[] = {"id"},
             *en[] = {"version",       "duration_seconds", "repetitions",
                      "start_seconds", "end_seconds",      "cycles"},
             *es[] = {"item", "title"};
  rows = get(v, "days");
  for (int i = 0; i < zx_length(rows); i++) {
    Value r = at(rows, i), a = get(r, "app"), rounds = get(r, "rounds");
    if (!fields(r, dn, 3, ds, 1, 1) || eq(get(r, "id"), "") ||
        (!undef(a) && !name(a)) || zx_number(get(r, "local_date")) <= 0 ||
        !integer(get(r, "started_at"), 0) || !integer(get(r, "updated_at"), 0) ||
        !zxv_is_array(rounds) || !fields(get(r, "details"), en, 6, es, 2, 1)) {
      return 0;
    }
    if (undef(get(r, "mood"))) {
      zx_set(r, "mood", 0);
    }
    Value mood = get(r, "mood");
    if (!integer(mood, 1) || zx_number(mood) < 0 || zx_number(mood) > 5) {
      return 0;
    }
    for (int j = 0; j < zx_length(rounds); j++) {
      if (!integer(at(rounds, j), 1)) {
        return 0;
      }
    }
  }
  return 1;
}

static Value valid_links(Value v) {
  return zx_bool(links_valid(v));
}

static Value reply_status(Value v) {
  return zx_call(zx_import("ziran/rpc/reply.ts", "replyStatus"), v);
}

static Value decode_read(Value text) {
  Value r = zx_call(zx_import("ziran/rpc/reply.ts", "reply"), text);
  if (!eq(get(r, "status"), "ok")) {
    return zx_props("status", get(r, "status"));
  }
  Value d = get(r, "data");
  return links_valid(d) ? zx_props("status", "ok", "data", d) : status("failed");
}

static Value decode_receipt(Value text) {
  return zx_call(zx_import("ziran/rpc/reply.ts", "revisionReply"), text);
}

static Value encode_edit(Value v) {
  const char *ss[] = {"base", "id", "session_id"};
  Value app = get(v, "app"), source = get(v, "source"), rounds = get(v, "rounds");
  if (!fields(v, 0, 0, ss, 3, 0) || !zx_truth(get(v, "base")) ||
      !zx_truth(get(v, "id")) || !zx_truth(get(v, "session_id")) ||
      !boolean(get(v, "deleted")) || !zxv_is_array(rounds) ||
      (!undef(app) && (!name(app) || (!undef(source) && (!integer(source, 1) ||
                                                         zx_number(source) < 0))))) {
    return zx_undefined();
  }
  for (int i = 0; i < zx_length(rounds); i++) {
    if (!integer(at(rounds, i), 1)) {
      return zx_undefined();
    }
  }
  return zxv_json_stringify(zx_props("base", get(v, "base"), "id", get(v, "id"),
                                     "session_id", get(v, "session_id"), "deleted",
                                     get(v, "deleted"), "rounds", rounds, "app", app,
                                     "source", undef(app) ? zx_undefined() : source));
}

static Value encode_open(Value v) {
  const char *ns[] = {"source", "local_date"}, *ss[] = {"id"};
  Value app = get(v, "app"), source = get(v, "source"), id = get(v, "id");
  if (!fields(v, ns, 2, ss, 1, 1) || zx_number(get(v, "local_date")) <= 0) {
    return zx_undefined();
  }
  if (undef(app)) {
    if (!zx_equal(source, zx(2)) && (!zx_equal(source, zx(1)) || !zx_truth(id))) {
      return zx_undefined();
    }
  } else if (!name(app) || zx_number(source) < 0 || !zx_truth(id)) {
    return zx_undefined();
  }
  return zxv_json_stringify(zx_props("source", source, "id", id, "local_date",
                                     get(v, "local_date"), "app", app));
}

static Value endpoints(void) {
  return zx_props("describeLinks", "habits.v1.links.describe", "links",
                  "habits.v1.links.read", "editLink", "habits.v1.links.edit",
                  "editLinkResult", "habits.v1.links.edit-result", "openLink",
                  "habits.v1.links.open");
}

static Value edit_request(Value v) {
  Value rounds = get(v, "rounds");
  if (!object(v) || !zxv_is_string(get(v, "base")) || !zx_truth(get(v, "base")) ||
      !name(get(v, "id")) || !zxv_is_string(get(v, "session_id")) ||
      !zx_truth(get(v, "session_id")) || !boolean(get(v, "deleted")) ||
      !zxv_is_array(rounds) || zx_length(rounds) > 256) {
    return zx_undefined();
  }
  Value copied = zx_array();
  for (int i = 0; i < zx_length(rounds); i++) {
    Value n = at(rounds, i);
    if (!integer(n, 1) || zx_number(n) < 0) {
      return zx_undefined();
    }
    push(copied, n);
  }
  return zx_props("base", get(v, "base"), "id", get(v, "id"), "session_id",
                  get(v, "session_id"), "deleted", get(v, "deleted"), "rounds", copied);
}

static Value settle(Value entry) {
  Value r = get(entry, "result"), poll = get(r, "poll");
  if (undef(poll)) {
    return r;
  }
  Value next = zx_call(poll);
  if (undef(next)) {
    return next;
  }
  zx_set(entry, "result",
         zx_props("status", get(next, "status"), "revision", get(next, "revision")));
  return next;
}

static Value receipt(Value r) {
  return zxv_json_stringify(zx_props("status", get(r, "status"), "data",
                                     zx_props("revision", get(r, "revision"))));
}

static Value service(Value ctx, Value args) {
  Value request = at(args, 0);
  if (eq(request, "api")) {
    return get(ctx, "identity");
  }
  Value env = parse(request);
  if (!object(env) || !zxv_is_string(get(env, "endpoint")) ||
      !zxv_is_string(get(env, "request"))) {
    return zx("{\"status\":\"invalid\"}");
  }
  Value active = zx_call(get(ctx, "current")), scope = get(env, "scope"),
        own = get(active, "scope"), p = get(active, "provider");
  if (undef(active) || !object(scope) || !zx_truth(get(own, "owner")) ||
      !zx_truth(get(own, "node")) ||
      !zx_equal(get(own, "owner"), get(scope, "owner")) ||
      !zx_equal(get(own, "node"), get(scope, "node")) ||
      !zx_equal(get(p, "id"), get(ctx, "id"))) {
    return zx("{\"status\":\"unavailable\"}");
  }
  if (!zx_equal(get(ctx, "owner"), p)) {
    zx_set(ctx, "owner", p);
    zx_set(ctx, "recent", zx_array());
    zx_set(ctx, "next", 0);
  }
  Value endpoint = get(env, "endpoint");
  if (eq(endpoint, "habits.v1.links.describe")) {
    return zxv_json_stringify(zx_props("source", get(p, "source"), "read", zx_bool(1),
                                       "edit", zx_bool(!undef(get(p, "edit"))), "open",
                                       zx_bool(!undef(get(p, "open")))));
  }
  if (eq(endpoint, "habits.v1.links.read")) {
    return zxv_json_stringify(zx_call(get(p, "read")));
  }
  Value decoded = zxv_json_parse_safe(get(env, "request"));
  if (!zx_truth(get(decoded, "ok"))) {
    return zx("{\"status\":\"invalid\"}");
  }
  Value v = get(decoded, "value"), recent = get(ctx, "recent");
  if (eq(endpoint, "habits.v1.links.edit-result")) {
    if (object(v)) {
      for (int i = 0; i < zx_length(recent); i++) {
        Value e = at(recent, i);
        if (zx_equal(get(e, "id"), get(v, "id"))) {
          Value r = settle(e);
          return undef(r) ? zx("{\"status\":\"pending\"}") : receipt(r);
        }
      }
    }
    return zx("{\"status\":\"unavailable\"}");
  }
  if (eq(endpoint, "habits.v1.links.edit")) {
    Value edit = get(p, "edit"), change = edit_request(v);
    if (undef(edit) || undef(change)) {
      return undef(edit) ? zx("{\"status\":\"unavailable\"}")
                         : zx("{\"status\":\"invalid\"}");
    }
    Value content = zxv_json_stringify(change);
    if (zx_length(content) > 4096) {
      return zx("{\"status\":\"invalid\"}");
    }
    for (int i = 0; i < zx_length(recent); i++) {
      Value e = at(recent, i);
      if (zx_equal(get(e, "id"), get(change, "id"))) {
        if (!zx_equal(get(e, "request"), content)) {
          return zx("{\"status\":\"invalid\"}");
        }
        Value r = settle(e);
        return undef(r) ? zx("{\"status\":\"pending\"}") : receipt(r);
      }
    }
    int next = (int)zx_number(get(ctx, "next"));
    Value last = at(recent, (next + 31) % 32);
    if (!undef(last) && undef(settle(last))) {
      return zx("{\"status\":\"unavailable\"}");
    }
    Value r = zx_call(edit, change);
    if (eq(get(r, "status"), "unavailable") && undef(get(r, "poll"))) {
      return receipt(r);
    }
    zxv_set(recent, zx(next),
            zx_props("id", get(change, "id"), "request", content, "result", r));
    zx_set(ctx, "next", (next + 1) % 32);
    return undef(get(r, "poll")) ? receipt(r) : zx("{\"status\":\"pending\"}");
  }
  if (eq(endpoint, "habits.v1.links.open")) {
    Value open = get(p, "open");
    double date = zx_number(get(v, "local_date"));
    if (undef(open)) {
      return zx("{\"status\":\"unavailable\"}");
    }
    if (!object(v) || !zx_equal(get(v, "source"), get(p, "source")) ||
        (!undef(get(v, "app")) && !zx_equal(get(v, "app"), get(p, "id"))) ||
        !name(get(v, "id")) || !integer(get(v, "local_date"), 0) || date < 10101 ||
        date > 99991231) {
      return zx("{\"status\":\"invalid\"}");
    }
    Value link = zx_props("source", get(p, "source"), "app", get(p, "id"), "id",
                          get(v, "id"), "local_date", get(v, "local_date"));
    return zxv_json_stringify(zx_props("status", zx_call(open, link)));
  }
  return zx("{\"status\":\"invalid\"}");
}

static Value create_service(Value id, Value current) {
  Value ctx = zx_props("id", id, "current", current, "identity",
                       zxv_json_stringify(zx_props("id", id, "api", 1)), "recent",
                       zx_array(), "next", 0);
  return zxv_bind(service, ctx);
}

static Value unregister(Value ctx, Value args) {
  (void)args;
  Value registry = get(ctx, "registry"), ps = get(registry, "providers"),
        remaining = zx_array();
  for (int i = 0; i < zx_length(ps); i++) {
    Value r = at(ps, i);
    if (!zx_equal(get(r, "revision"), get(ctx, "revision"))) {
      push(remaining, r);
    }
  }
  zx_set(registry, "providers", remaining);
  return zx_undefined();
}

static Value register_provider(Value ctx, Value args) {
  Value p = at(args, 0), source = get(p, "source"), ps = get(ctx, "providers");
  if (!name(get(p, "id")) || !integer(source, 1) || zx_number(source) < 0) {
    return zx_undefined();
  }
  for (int i = 0; i < zx_length(ps); i++) {
    Value old = get(at(ps, i), "provider");
    if (zx_equal(get(old, "id"), get(p, "id")) ||
        (!zx_equal(source, zx(0)) && zx_equal(source, get(old, "source")))) {
      return zx_undefined();
    }
  }
  double n = zx_number(get(ctx, "serial")) + 1;
  zx_set(ctx, "serial", n);
  Value revision = zx_text(n);
  push(ps, zx_props("provider", p, "revision", revision));
  return zxv_bind(unregister, zx_props("registry", ctx, "revision", revision));
}

static Value snapshots(Value ctx) {
  Value ps = get(ctx, "providers"), rs = zx_array();
  for (int i = 0; i < zx_length(ps); i++) {
    Value p = get(at(ps, i), "provider"), r = zx_call(get(p, "read")),
          d = get(r, "data");
    if (eq(get(r, "status"), "ok") && !undef(d)) {
      int valid = 1;
      Value ts = get(d, "targets"), ds = get(d, "days");
      for (int j = 0; j < zx_length(ts); j++) {
        Value t = at(ts, j);
        valid =
            zx_equal(get(t, "source"), get(p, "source")) && name(get(t, "id")) &&
            (!zx_equal(get(p, "source"), zx(0)) || zx_equal(get(t, "mask"), zx(0))) &&
            valid;
      }
      for (int j = 0; j < zx_length(ds); j++) {
        valid = zx_equal(get(at(ds, j), "source"), get(p, "source")) && valid;
      }
      push(rs, valid ? r : status("failed"));
    } else {
      push(rs, eq(get(r, "status"), "ok") ? status("failed")
                                          : zx_props("status", get(r, "status")));
    }
  }
  return rs;
}

static Value combine(Value ctx, Value rs) {
  Value ts = zx_array(), ds = zx_array(), versions = zx_array(),
        ps = get(ctx, "providers");
  int available = 0, failed = 0;
  for (int i = 0; i < zx_length(rs); i++) {
    Value r = at(rs, i), v = get(r, "data");
    if (undef(v)) {
      failed = failed || eq(get(r, "status"), "failed");
      continue;
    }
    Value registration = at(ps, i), p = get(registration, "provider");
    push(versions,
         zx_list(get(p, "id"), get(registration, "revision"), get(v, "revision")));
    available = 1;
    Value rows = get(v, "targets");
    for (int j = 0; j < zx_length(rows); j++) {
      Value t = copy(at(rows, j));
      zx_set(t, "app", get(p, "id"));
      zx_set(t, "openable",
             zx_bool((!undef(get(p, "open")) || !undef(get(p, "openRemote"))) &&
                     !zx_equal(get(t, "openable"), zx_bool(0))));
      zx_set(
          t, "editable",
          zx_bool(!undef(get(p, "edit")) && !zx_equal(get(t, "editable"), zx_bool(0))));
      push(ts, t);
    }
    rows = get(v, "days");
    for (int j = 0; j < zx_length(rows); j++) {
      Value d = copy(at(rows, j));
      zx_set(d, "app", get(p, "id"));
      push(ds, d);
    }
  }
  return available ? zx_props("status", "ok", "data",
                              zx_props("revision", zxv_json_stringify(versions),
                                       "targets", ts, "days", ds))
                   : status(failed ? "failed" : "unavailable");
}

static int current(Value ctx) {
  return zx_truth(zx_call(get(ctx, "current")));
}

static Value registry_read(Value ctx, Value args) {
  (void)args;
  return current(ctx) ? combine(ctx, snapshots(ctx)) : status("unavailable");
}

static int matches(Value base, Value registration, Value revision) {
  Value rows = parse(base);
  if (!zxv_is_array(rows)) {
    return 0;
  }
  for (int i = 0; i < zx_length(rows); i++) {
    Value row = at(rows, i);
    if (zxv_is_array(row) && zx_length(row) == 3 &&
        zx_equal(at(row, 0), get(get(registration, "provider"), "id")) &&
        zx_equal(at(row, 1), get(registration, "revision")) &&
        zx_equal(at(row, 2), revision)) {
      return 1;
    }
  }
  return 0;
}

static Value finish(Value ctx, Value r) {
  if (eq(get(r, "status"), "ok")) {
    zx_call(get(ctx, "committed"));
  }
  return r;
}

static Value edit_poll(Value ctx, Value args) {
  (void)args;
  Value registry = get(ctx, "registry");
  if (!current(registry)) {
    return result("unavailable", zx(""));
  }
  Value r = zx_call(get(ctx, "poll"));
  return undef(r) ? r : finish(registry, r);
}

static Value registry_edit(Value ctx, Value args) {
  Value change = at(args, 0);
  if (!current(ctx)) {
    return result("unavailable", zx(""));
  }
  Value rs = snapshots(ctx), combined = get(combine(ctx, rs), "data");
  if (undef(combined)) {
    return result("unavailable", zx(""));
  }
  Value rev = get(combined, "revision"), app = get(change, "app"),
        source = get(change, "source"), ps = get(ctx, "providers");
  if (undef(app) && !zx_equal(rev, get(change, "base"))) {
    return result("conflict", rev);
  }
  int owner = -1;
  for (int i = 0; i < zx_length(rs); i++) {
    Value d = get(at(rs, i), "data"), p = get(at(ps, i), "provider");
    if (undef(d) || (!undef(app) && !zx_equal(get(p, "id"), app)) ||
        (!undef(source) && !zx_equal(get(p, "source"), source))) {
      continue;
    }
    Value days = get(d, "days");
    for (int j = 0; j < zx_length(days); j++) {
      if (zx_equal(get(at(days, j), "id"), get(change, "session_id"))) {
        if (owner != -1) {
          return result("conflict", rev);
        }
        owner = i;
      }
    }
  }
  Value registration = owner < 0 ? zx_undefined() : at(ps, owner),
        p = get(registration, "provider"),
        d = owner < 0 ? zx_undefined() : get(at(rs, owner), "data"),
        apply = get(p, "edit");
  if (undef(apply) || undef(d)) {
    return result("unavailable", rev);
  }
  if (!undef(app) && !matches(get(change, "base"), registration, get(d, "revision"))) {
    return result("conflict", rev);
  }
  Value response = zx_call(
            apply, zx_props("base", get(d, "revision"), "id", get(change, "id"),
                            "session_id", get(change, "session_id"), "rounds",
                            get(change, "rounds"), "deleted", get(change, "deleted"))),
        poll = get(response, "poll");
  if (undef(poll)) {
    return finish(ctx, response);
  }
  return zx_props("status", "unavailable", "revision", "", "poll",
                  zxv_bind(edit_poll, zx_props("registry", ctx, "poll", poll)));
}

static Value registry_open(Value ctx, Value args) {
  Value link = at(args, 0);
  if (!current(ctx)) {
    return zx("unavailable");
  }
  Value ps = get(ctx, "providers");
  for (int i = 0; i < zx_length(ps); i++) {
    Value p = get(at(ps, i), "provider"), source = get(link, "source"),
          app = get(link, "app");
    if (zx_equal(get(p, "source"), source) &&
        (undef(app) ? !zx_equal(source, zx(0)) : zx_equal(get(p, "id"), app))) {
      if (!undef(get(p, "openRemote"))) {
        return zx_call(get(p, "openRemote"), link);
      }
      if (!undef(get(p, "open"))) {
        return zx_call(get(p, "open"), link);
      }
    }
  }
  return zx("unavailable");
}

static Value create_registry(Value current_fn, Value committed) {
  Value ctx = zx_props("current", current_fn, "committed", committed, "serial", 0,
                       "providers", zx_array());
  return zx_props("register", zxv_bind(register_provider, ctx), "store",
                  zx_props("read", zxv_bind(registry_read, ctx), "edit",
                           zxv_bind(registry_edit, ctx), "open",
                           zxv_bind(registry_open, ctx)));
}

static Value round_seconds(Value text) {
  if (zx_length(text) < 1 || zx_length(text) > 3) {
    return zx(NAN);
  }
  double n = 0;
  for (int i = 0; i < zx_length(text); i++) {
    double d = zx_char_code(text, i) - 48;
    if (d < 0 || d > 9) {
      return zx(NAN);
    }
    n = n * 10 + d;
  }
  return zx(n > 0 ? n : NAN);
}

static Value target_for(Value links, Value row) {
  Value ts = get(links, "targets");
  for (int i = 0; i < zx_length(ts); i++) {
    Value t = at(ts, i);
    if (zx_equal(get(t, "source"), get(row, "source")) &&
        zx_equal(get(t, "activity"), get(row, "activity")) &&
        zx_equal(get(t, "app"), get(row, "app"))) {
      return t;
    }
  }
  return zx_undefined();
}

static Value can_edit(Value links, Value row, Value round) {
  Value t = target_for(links, row), view = get(t, "view");
  if (undef(t) || zx_equal(get(t, "editable"), zx_bool(0))) {
    return zx_bool(0);
  }
  return zx_bool(eq(view, "rounds") || (!zx_truth(round) && (eq(view, "duration") ||
                                                             eq(view, "repetitions"))));
}

static Value session_change(Value links, Value row, Value round, Value action,
                            Value text, Value id) {
  Value rounds = get(row, "rounds");
  double index = zx_number(round);
  int deleting = eq(action, "delete-session");
  if (zx_length(rounds) > 256 || !zx_truth(can_edit(links, row, zx_bool(!deleting))) ||
      (!deleting &&
       (index < 0 || index >= zx_length(rounds) || floor(index) != index))) {
    return zx_undefined();
  }
  if (!deleting && !eq(action, "delete-round") && !eq(action, "save-round")) {
    return zx_undefined();
  }
  Value seconds = round_seconds(text);
  double n = zx_number(seconds);
  if (eq(action, "save-round") && n != n) {
    return zx_undefined();
  }
  Value changed = zx_array();
  for (int i = 0; i < zx_length(rounds); i++) {
    if (i != index || !eq(action, "delete-round")) {
      push(changed, i == index && eq(action, "save-round") ? seconds : at(rounds, i));
    }
  }
  return zx_props(
      "base", get(links, "revision"), "id", id, "session_id", get(row, "id"), "source",
      get(row, "source"), "app", get(row, "app"), "rounds", changed, "deleted",
      zx_bool(deleting || (eq(action, "delete-round") && zx_length(changed) == 0)));
}

static void zx_module_init(void) {
  zxv_types("./links.types.d.ts");
  zxv_export("validLinkName", zxv_callback(valid_name), "(value: string) => boolean");
  zxv_export("validLinks", zxv_callback(valid_links),
             "(value: unknown) => value is Links");
  zxv_export("replyStatus", zxv_callback(reply_status), "(value: unknown) => Status");
  zxv_export("decodeLinkRead", zxv_callback(decode_read),
             "(text: string | undefined) => LinkRead");
  zxv_export("decodeLinkReceipt", zxv_callback(decode_receipt),
             "(text: string | undefined) => LinkReceipt");
  zxv_export("encodeLinkEdit", zxv_callback(encode_edit),
             "(value: LinkEdit) => string | undefined");
  zxv_export("encodeLinkOpen", zxv_callback(encode_open),
             "(value: LinkOpen) => string | undefined");
  zxv_export("createLinkRegistry", zxv_callback(create_registry),
             "(current: () => boolean, committed: () => void) => LinkRegistry");
  zxv_export("createLinkService", zxv_callback(create_service),
             "(id: string, current: () => LinkServiceSession | undefined) => (request: "
             "string) => string");
  zxv_export("linkCapability", zx("xyz.waozi.habits.links"), "string");
  zxv_export("linkVersion", zx(1), "number");
  zxv_export("installedLinksContract",
             zx_props("name", "xyz.waozi.habits.links", "version", 1),
             "{ name: string; version: number }");
  Value es = endpoints();
  zxv_export("linkEndpoints", es,
             "{ describeLinks: string; links: string; editLink: string; "
             "editLinkResult: string; openLink: string }");
  zxv_export("installedLinksEndpoints", es,
             "{ describeLinks: string; links: string; editLink: string; "
             "editLinkResult: string; openLink: string }");
  zxv_export("roundSeconds", zxv_callback(round_seconds), "(text: string) => number");
  zxv_export("canEditSession", zxv_callback(can_edit),
             "(links: Links, row: LinkDay, round: boolean) => boolean");
  zxv_export("sessionChange", zxv_callback(session_change),
             "(links: Links, row: LinkDay, round: number, action: string, text: "
             "string, id: string) => LinkEdit | undefined");
}
