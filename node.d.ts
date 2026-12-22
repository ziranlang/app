// Generated from the ZX01 image descriptor table.
export type NodeErrorCode = "unavailable" | "conflict" | "invalid";
export type NodeOk = "ok";
export type NodePending = "pending";
export type NodeDone = "done";
export type NodeCancelled = "cancelled";
export type NodeFailed = "error";

export interface NodeError {
  code: NodeErrorCode;
  message: string;
}

export interface NodeFailure {
  status: NodeFailed;
  error: NodeError;
}

export interface NodeRevision {
  status: NodeOk;
  revision: string;
}

export type NodeRevisionResult = NodeRevision | NodeFailure;

export interface NodePage {
  status: NodeOk;
  ids: string[];
  revision: string;
  nextCursor?: string;
}

export type NodePageResult = NodePage | NodeFailure;

export interface NodeListOptions {
  trashed: boolean;
  cursor?: string;
  limit?: number;
}

export interface NodePickPending {
  state: NodePending;
}

export interface NodePickDone {
  state: NodeDone;
  ids: string[];
  revision: string;
}

export interface NodePickCancelled {
  state: NodeCancelled;
}

export interface NodePickError {
  state: NodeFailed;
  error: NodeError;
}

export type NodePickResult =
  NodePickPending | NodePickDone | NodePickCancelled | NodePickError;

export interface NodePick {
  poll: () => NodePickResult;
}

export interface NodeClient {
  revision: () => NodeRevisionResult;
  list: (arg0: NodeListOptions) => NodePageResult;
  trash: (arg0: string, arg1: string) => NodeRevisionResult;
  restore: (arg0: string, arg1: string) => NodeRevisionResult;
  pick: () => NodePick;
}

export interface NodeInstalledApi {
  id: string;
  api: number;
}

export interface NodeScope {
  owner: string;
  node: string;
}

export declare const nodeContract: string;
export declare const nodePageLimit: number;

export declare function createNodeClient(
  arg0: (arg0: string) => string | undefined,
  arg1: NodeInstalledApi,
  arg2: NodeScope
): NodeClient;
