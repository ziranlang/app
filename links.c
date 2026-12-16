#include <zx.h>

static void zx_module_init(void) {
  zxv_types("./links.types.d.ts");
  zxv_export("validLinkName", zx_import("./links-core.c", "validLinkName"),
             "(value: string) => boolean");
  zxv_export("validLinks", zx_import("./links-core.c", "validLinks"),
             "(value: unknown) => value is Links");
  zxv_export("replyStatus", zx_import("./links-core.c", "replyStatus"),
             "(value: unknown) => Status");
  zxv_export("decodeLinkRead", zx_import("./links-core.c", "decodeLinkRead"),
             "(text: string | undefined) => LinkRead");
  zxv_export("decodeLinkReceipt", zx_import("./links-core.c", "decodeLinkReceipt"),
             "(text: string | undefined) => LinkReceipt");
  zxv_export("encodeLinkEdit", zx_import("./links-core.c", "encodeLinkEdit"),
             "(value: LinkEdit) => string | undefined");
  zxv_export("encodeLinkOpen", zx_import("./links-core.c", "encodeLinkOpen"),
             "(value: LinkOpen) => string | undefined");
  zxv_export("createLinkRegistry", zx_import("./links-core.c", "createLinkRegistry"),
             "(current: () => boolean, committed: () => void) => LinkRegistry");
  zxv_export("createLinkService", zx_import("./links-core.c", "createLinkService"),
             "(id: string, current: () => LinkServiceSession | undefined) => (request: "
             "string) => string");
  zxv_export("linkCapability", zx_import("./links-core.c", "linkCapability"), "string");
  zxv_export("linkVersion", zx_import("./links-core.c", "linkVersion"), "number");
  zxv_export("installedLinksContract",
             zx_import("./links-core.c", "installedLinksContract"),
             "{ name: string; version: number }");
  zxv_export("linkEndpoints", zx_import("./links-core.c", "linkEndpoints"),
             "{ describeLinks: string; links: string; editLink: string; "
             "editLinkResult: string; openLink: string }");
  zxv_export("installedLinksEndpoints",
             zx_import("./links-core.c", "installedLinksEndpoints"),
             "{ describeLinks: string; links: string; editLink: string; "
             "editLinkResult: string; openLink: string }");
  zxv_export("roundSeconds", zx_import("./links-core.c", "roundSeconds"),
             "(text: string) => number");
  zxv_export("canEditSession", zx_import("./links-core.c", "canEditSession"),
             "(links: Links, row: LinkDay, round: boolean) => boolean");
  zxv_export("sessionChange", zx_import("./links-core.c", "sessionChange"),
             "(links: Links, row: LinkDay, round: number, action: string, text: "
             "string, id: string) => LinkEdit | undefined");
  zxv_export("installedLinks", zx_import("./links-installed.c", "installedLinks"),
             "(registry: LinkRegistry, scope: { owner: string; node: string }, "
             "sourceForApp?: (id: string) => number) => InstalledLinks");
  zxv_export(
      "linkStore", zx_import("./links-installed.c", "linkStore"),
      "(call: (endpoint: string, request: string) => string | undefined) => LinkStore");
}
