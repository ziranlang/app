#include <zx.h>

static void zx_module_init(void) {
  zxv_export("validLinkName", zx_import("./links-core.c", "validLinkName"));
  zxv_export("validLinks", zx_import("./links-core.c", "validLinks"));
  zxv_export("replyStatus", zx_import("./links-core.c", "replyStatus"));
  zxv_export("decodeLinkRead", zx_import("./links-core.c", "decodeLinkRead"));
  zxv_export("decodeLinkReceipt", zx_import("./links-core.c", "decodeLinkReceipt"));
  zxv_export("encodeLinkEdit", zx_import("./links-core.c", "encodeLinkEdit"));
  zxv_export("encodeLinkOpen", zx_import("./links-core.c", "encodeLinkOpen"));
  zxv_export("createLinkRegistry", zx_import("./links-core.c", "createLinkRegistry"));
  zxv_export("createLinkService", zx_import("./links-core.c", "createLinkService"));
  zxv_export("linkCapability", zx_import("./links-core.c", "linkCapability"));
  zxv_export("linkVersion", zx_import("./links-core.c", "linkVersion"));
  zxv_export("installedLinksContract",
             zx_import("./links-core.c", "installedLinksContract"));
  zxv_export("linkEndpoints", zx_import("./links-core.c", "linkEndpoints"));
  zxv_export("installedLinksEndpoints",
             zx_import("./links-core.c", "installedLinksEndpoints"));
  zxv_export("roundSeconds", zx_import("./links-core.c", "roundSeconds"));
  zxv_export("canEditSession", zx_import("./links-core.c", "canEditSession"));
  zxv_export("sessionChange", zx_import("./links-core.c", "sessionChange"));
  zxv_export("installedLinks", zx_import("./links-installed.c", "installedLinks"));
  zxv_export(
      "linkStore", zx_import("./links-installed.c", "linkStore"));
}
