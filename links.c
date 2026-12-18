#include <zx.h>

typedef enum {
  Status_failed,
  Status_ok,
  Status_missing,
  Status_unavailable,
  Status_conflict,
  Status_invalid,
} Status;

typedef enum {
  LinkView_open,
  LinkView_rounds,
  LinkView_duration,
  LinkView_repetitions,
} LinkView;

typedef struct LinkTarget {
  ZX_STRING_INDEX ZX_UNKNOWN zx_value field;
  double source;
  ZX_OPTIONAL const char * app;
  const char * id;
  double activity;
  double mask;
  const char * name;
  const char * name_key;
  double icon;
  ZX_OPTIONAL LinkView view;
  ZX_OPTIONAL _Bool exclusive;
  ZX_OPTIONAL _Bool editable;
  ZX_OPTIONAL _Bool openable;
} LinkTarget;

typedef struct LinkDetails {
  ZX_STRING_INDEX ZX_UNKNOWN zx_value field;
  double version;
  double duration_seconds;
  double repetitions;
  double start_seconds;
  double end_seconds;
  double cycles;
  const char * item;
  const char * title;
} LinkDetails;

typedef struct LinkDay {
  ZX_STRING_INDEX ZX_UNKNOWN zx_value field;
  double source;
  ZX_OPTIONAL const char * app;
  const char * id;
  double activity;
  double local_date;
  double started_at;
  double updated_at;
  double mood;
  ZX_ARRAY double rounds;
  LinkDetails details;
} LinkDay;

typedef struct Links {
  ZX_STRING_INDEX ZX_UNKNOWN zx_value field;
  const char * revision;
  ZX_ARRAY LinkTarget targets;
  ZX_ARRAY LinkDay days;
} Links;

typedef struct LinkEdit {
  ZX_STRING_INDEX ZX_UNKNOWN zx_value field;
  const char * base;
  const char * id;
  const char * session_id;
  ZX_OPTIONAL double source;
  ZX_OPTIONAL const char * app;
  ZX_ARRAY double rounds;
  _Bool deleted;
} LinkEdit;

typedef struct LinkOpen {
  ZX_STRING_INDEX ZX_UNKNOWN zx_value field;
  double source;
  ZX_OPTIONAL const char * app;
  const char * id;
  double local_date;
} LinkOpen;

typedef struct SyncState {
  ZX_STRING_INDEX ZX_UNKNOWN zx_value field;
  _Bool pending;
  const char * revision;
} SyncState;

typedef struct LinkRead {
  Status status;
  ZX_OPTIONAL Links data;
} LinkRead;

typedef struct LinkResult {
  Status status;
  const char * revision;
} LinkResult;

/* flattened from: LinkResult */
typedef struct LinkReceipt {
  Status status;
  const char * revision;
  ZX_OPTIONAL union {
  LinkResult u0;
  ZX_UNDEFINED zx_value u1;
  } (*poll)(
);
} LinkReceipt;

typedef struct LinkOpenOperation {
  union {
  Status u0;
  ZX_UNDEFINED zx_value u1;
  } (*poll)(
);
} LinkOpenOperation;

typedef struct LinkStore {
  ZX_OPTIONAL LinkRead (*read)(
);
  ZX_OPTIONAL LinkReceipt (*edit)(
    LinkEdit change
);
  ZX_OPTIONAL union {
  Status u0;
  LinkOpenOperation u1;
  } (*open)(
    LinkOpen link
);
} LinkStore;

typedef struct LinkProvider {
  const char * id;
  double source;
  LinkRead (*read)(
);
  ZX_OPTIONAL LinkReceipt (*edit)(
    LinkEdit change
);
  ZX_OPTIONAL Status (*open)(
    LinkOpen link
);
  ZX_OPTIONAL LinkOpenOperation (*openRemote)(
    LinkOpen link
);
} LinkProvider;

typedef struct LinkServiceSession {
  struct {
    const char * owner;
    const char * node;
    } scope;
  LinkProvider provider;
} LinkServiceSession;

typedef struct LinkRegistry {
  ZX_NAME("register") union {
  void (*u0)(
);
  ZX_UNDEFINED zx_value u1;
  } (*_register)(
    LinkProvider provider
);
  LinkStore store;
} LinkRegistry;

typedef struct InstalledLinks {
  LinkStore store;
  _Bool (*frame)(
);
  _Bool (*refresh)(
);
  void (*release)(
);
} InstalledLinks;

_Bool validLinkName(
    const char * value
);

_Bool validLinks(
    ZX_UNKNOWN zx_value value
);

Status replyStatus(
    ZX_UNKNOWN zx_value value
);

LinkRead decodeLinkRead(
    union {
    const char * u0;
    ZX_UNDEFINED zx_value u1;
    } text
);

LinkReceipt decodeLinkReceipt(
    union {
    const char * u0;
    ZX_UNDEFINED zx_value u1;
    } text
);

union {
  const char * u0;
  ZX_UNDEFINED zx_value u1;
  } encodeLinkEdit(
    LinkEdit value
);

union {
  const char * u0;
  ZX_UNDEFINED zx_value u1;
  } encodeLinkOpen(
    LinkOpen value
);

LinkRegistry createLinkRegistry(
    _Bool (*current)(
),
    void (*committed)(
)
);

const char * (*createLinkService(
    const char * id,
    union {
  LinkServiceSession u0;
  ZX_UNDEFINED zx_value u1;
  } (*current)(
)
))(
    const char * request
);

ZX_STRING extern const zx_value linkCapability;

ZX_NUMBER extern const zx_value linkVersion;

extern const struct {
  const char * name;
  double version;
} installedLinksContract;

extern const struct {
  const char * describeLinks;
  const char * links;
  const char * editLink;
  const char * editLinkResult;
  const char * openLink;
} linkEndpoints;

extern const struct {
  const char * describeLinks;
  const char * links;
  const char * editLink;
  const char * editLinkResult;
  const char * openLink;
} installedLinksEndpoints;

double roundSeconds(
    const char * text
);

_Bool canEditSession(
    Links links,
    LinkDay row,
    _Bool round
);

union {
  LinkEdit u0;
  ZX_UNDEFINED zx_value u1;
  } sessionChange(
    Links links,
    LinkDay row,
    double round,
    const char * action,
    const char * text,
    const char * id
);

InstalledLinks installedLinks(
    LinkRegistry registry,
    struct {
  const char * owner;
  const char * node;
  } scope,
    ZX_OPTIONAL double (*sourceForApp)(
    const char * id
)
);

LinkStore linkStore(
    union {
  const char * u0;
  ZX_UNDEFINED zx_value u1;
  } (*call)(
    const char * endpoint,
    const char * request
)
);

static void zx_module_init(void) {
  zxv_declared_public();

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
