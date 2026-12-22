/* Copyright (c) 2026, waozi. BSD-3-Clause; see LICENSE. */
#include <zx.h>

typedef enum {
  NodeErrorCode_unavailable,
  NodeErrorCode_conflict,
  NodeErrorCode_invalid
} NodeErrorCode;

typedef enum { NodeOk_ok } NodeOk;

typedef enum { NodePending_pending } NodePending;

typedef enum { NodeDone_done } NodeDone;

typedef enum { NodeCancelled_cancelled } NodeCancelled;

typedef enum { NodeFailed_error } NodeFailed;

typedef struct NodeError {
  NodeErrorCode code;
  const char *message;
} NodeError;

typedef struct NodeFailure {
  NodeFailed status;
  NodeError error;
} NodeFailure;

typedef struct NodeRevision {
  NodeOk status;
  const char *revision;
} NodeRevision;

typedef union NodeRevisionResult {
  NodeRevision u0;
  NodeFailure u1;
} NodeRevisionResult;

typedef struct NodePage {
  NodeOk status;
  ZX_ARRAY const char *ids;
  const char *revision;
  ZX_OPTIONAL const char *nextCursor;
} NodePage;

typedef union NodePageResult {
  NodePage u0;
  NodeFailure u1;
} NodePageResult;

typedef struct NodeListOptions {
  _Bool trashed;
  ZX_OPTIONAL const char *cursor;
  ZX_OPTIONAL double limit;
} NodeListOptions;

typedef struct NodePickPending {
  NodePending state;
} NodePickPending;

typedef struct NodePickDone {
  NodeDone state;
  ZX_ARRAY const char *ids;
  const char *revision;
} NodePickDone;

typedef struct NodePickCancelled {
  NodeCancelled state;
} NodePickCancelled;

typedef struct NodePickError {
  NodeFailed state;
  NodeError error;
} NodePickError;

typedef union NodePickResult {
  NodePickPending u0;
  NodePickDone u1;
  NodePickCancelled u2;
  NodePickError u3;
} NodePickResult;

typedef struct NodePick {
  NodePickResult (*poll)(void);
} NodePick;

typedef struct NodeClient {
  NodeRevisionResult (*revision)(void);
  NodePageResult (*list)(NodeListOptions options);
  NodeRevisionResult (*trash)(const char *id, const char *expectedRevision);
  NodeRevisionResult (*restore)(const char *id, const char *expectedRevision);
  NodePick (*pick)(void);
} NodeClient;

typedef struct NodeInstalledApi {
  const char *id;
  double api;
} NodeInstalledApi;

typedef struct NodeScope {
  const char *owner;
  const char *node;
} NodeScope;

NodeClient createNodeClient(
    union {
      const char *u0;
      ZX_UNDEFINED zx_value u1;
    } (*transport)(const char *request),
    NodeInstalledApi app, NodeScope scope);
ZX_NUMBER extern const zx_value nodePageLimit;
ZX_STRING extern const zx_value nodeContract;

static void zx_module_init(void) {
  zxv_declared_public();
  zxv_export("createNodeClient", zx_import("./node-core.c", "createNodeClient"));
  zxv_export("nodePageLimit", zx(256));
  zxv_export("nodeContract", zx("org.ziranlang.app.node"));
}
