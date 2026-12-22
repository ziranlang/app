#include <zx.h>

/* Synthetic transport fixture for Java: count requests, return no provider. */
static Value unavailable_transport(Value state, Value args) {
  (void)args;
  zx_set(state, "calls", zx_number(zx_get(state, "calls")) + 1);
  return zx_undefined();
}

static void zx_module_init(void) {
  Value create = zx_import("ziran/app/node", "createNodeClient");
  Value maximum = zx_import("ziran/app/node", "nodePageLimit");
  Value values = zx_import("../../../../examples/python-libs/values.c", "Values");
  Value state = zx_props("calls", 0);
  zxv_export("createNodeClient", create);
  zxv_export("nodePageLimit", maximum);
  zxv_export("record", zx_get(values, "record"));
  zxv_export("undefinedValue", zx_undefined());
  zxv_export("Node",
             zx_props("createNodeClient", create, "nodePageLimit", maximum,
                      "unavailableTransport", zxv_bind(unavailable_transport, state),
                      "transportState", state));
}
