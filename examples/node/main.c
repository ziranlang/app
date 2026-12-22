#include <assert.h>
#include <zx.h>

static int calls;

static Value unavailable_transport(Value request) {
  (void)request;
  calls++;
  return zx_undefined();
}

static void failure(Value result, const char *tag, const char *code) {
  assert(zx_equal(zx_get(result, tag), "error"));
  assert(zx_equal(zx_get(zx_get(result, "error"), "code"), code));
}

int main(void) {
  Value create = zx_import("ziran/app/node", "createNodeClient");
  Value maximum = zx_import("ziran/app/node", "nodePageLimit");
  Value client = zx_call(create, zxv_callback(unavailable_transport),
                         zx_props("id", "documents", "api", 1),
                         zx_props("owner", "owner-😀", "node", "local-é"));
  failure(zx_method(client, "revision"), "status", "unavailable");
  assert(calls == 1);

  int before_invalid = calls;
  double limits[] = {0, -1, 1.5, zx_number(maximum) + 1};
  for (int i = 0; i < 4; i++) {
    Value page =
        zx_method(client, "list", zx_props("trashed", zx_bool(0), "limit", limits[i]));
    failure(page, "status", "invalid");
  }
  assert(calls == before_invalid);

  Value pick = zx_method(client, "pick");
  failure(zx_method(pick, "poll"), "state", "unavailable");
  assert(calls == before_invalid + 1);
  zx_method(pick, "poll");
  assert(calls == before_invalid + 1);

  failure(zx_method(client, "trash", "照片/😀?a=1#b", "版本/😀"), "status",
          "unavailable");
  assert(calls == before_invalid + 2);
  zxv_print(zx("PASS: app/node unavailable transport and bounded limits"));
  return 0;
}
