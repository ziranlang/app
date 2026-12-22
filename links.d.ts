// Generated from the ZX01 image descriptor table.
export interface LinkStore {
  read?: () => LinkRead;
  edit?: (arg0: LinkEdit) => LinkReceipt;
  open?: (arg0: LinkOpen) => Status | LinkOpenOperation;
}

export interface LinkOpenOperation {
  poll: () => Status | undefined;
}

export type Status =
  "failed" | "ok" | "missing" | "unavailable" | "conflict" | "invalid";

export interface LinkOpen {
  [field: string]: unknown;
  source: number;
  app?: string;
  id: string;
  local_date: number;
}

export interface LinkReceipt {
  status: Status;
  revision: string;
  poll?: () => LinkResult | undefined;
}

export interface LinkResult {
  status: Status;
  revision: string;
}

export interface LinkEdit {
  [field: string]: unknown;
  base: string;
  id: string;
  session_id: string;
  source?: number;
  app?: string;
  rounds: number[];
  deleted: boolean;
}

export interface LinkRead {
  status: Status;
  data?: Links;
}

export interface Links {
  [field: string]: unknown;
  revision: string;
  targets: LinkTarget[];
  days: LinkDay[];
}

export interface LinkDay {
  [field: string]: unknown;
  source: number;
  app?: string;
  id: string;
  activity: number;
  local_date: number;
  started_at: number;
  updated_at: number;
  mood: number;
  rounds: number[];
  details: LinkDetails;
}

export interface LinkDetails {
  [field: string]: unknown;
  version: number;
  duration_seconds: number;
  repetitions: number;
  start_seconds: number;
  end_seconds: number;
  cycles: number;
  item: string;
  title: string;
}

export interface LinkTarget {
  [field: string]: unknown;
  source: number;
  app?: string;
  id: string;
  activity: number;
  mask: number;
  name: string;
  name_key: string;
  icon: number;
  view?: LinkView;
  exclusive?: boolean;
  editable?: boolean;
  openable?: boolean;
}

export type LinkView = "open" | "rounds" | "duration" | "repetitions";

export interface InstalledLinks {
  store: LinkStore;
  frame: () => boolean;
  refresh: () => boolean;
  release: () => void;
}

export interface LinkRegistry {
  register: (arg0: LinkProvider) => (() => void) | undefined;
  store: LinkStore;
}

export interface LinkProvider {
  id: string;
  source: number;
  read: () => LinkRead;
  edit?: (arg0: LinkEdit) => LinkReceipt;
  open?: (arg0: LinkOpen) => Status;
  openRemote?: (arg0: LinkOpen) => LinkOpenOperation;
}

export interface LinkServiceSession {
  scope: { owner: string; node: string };
  provider: LinkProvider;
}

export interface SyncState {
  [field: string]: unknown;
  pending: boolean;
  revision: string;
}

export declare function linkStore(
  arg0: (arg0: string, arg1: string) => string | undefined
): LinkStore;

export declare function installedLinks(
  arg0: LinkRegistry,
  arg1: { owner: string; node: string },
  arg2?: (arg0: string) => number
): InstalledLinks;

export declare function sessionChange(
  arg0: Links,
  arg1: LinkDay,
  arg2: number,
  arg3: string,
  arg4: string,
  arg5: string
): LinkEdit | undefined;

export declare function canEditSession(
  arg0: Links,
  arg1: LinkDay,
  arg2: boolean
): boolean;

export declare function roundSeconds(arg0: string): number;

export declare const installedLinksEndpoints: {
  describeLinks: string;
  links: string;
  editLink: string;
  editLinkResult: string;
  openLink: string;
};
export declare const linkEndpoints: {
  describeLinks: string;
  links: string;
  editLink: string;
  editLinkResult: string;
  openLink: string;
};
export declare const installedLinksContract: { name: string; version: number };
export declare const linkVersion: number;
export declare const linkCapability: string;

export declare function createLinkService(
  arg0: string,
  arg1: () => LinkServiceSession | undefined
): (arg0: string) => string;

export declare function createLinkRegistry(
  arg0: () => boolean,
  arg1: () => void
): LinkRegistry;

export declare function encodeLinkOpen(arg0: LinkOpen): string | undefined;

export declare function encodeLinkEdit(arg0: LinkEdit): string | undefined;

export declare function decodeLinkReceipt(arg0: string | undefined): LinkReceipt;

export declare function decodeLinkRead(arg0: string | undefined): LinkRead;

export declare function replyStatus(arg0: unknown): Status;

export declare function validLinks(arg0: unknown): boolean;

export declare function validLinkName(arg0: string): boolean;
