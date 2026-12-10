// Shared installed applications (generic module).

// The native runtime resolves one current installation per stable application
// ID at every service call: it reads the current revision of the shared
// registry, verifies its recorded digest and invokes the exported service of
// the installed artifact through the shared application service binding.
import { native, service } from "ziran";

// The one literal service binding of this module: the generic installed
// application entry point registered by the runtime. Every installed
// application is reached through this binding by stable ID, so no product
// identity is hardcoded here.
const apps = service("apps");

/** One string request / one string reply, as bound with `service("<id>")`. */
export type BoundService = (request: string) => string | undefined;

/** The identity reply of an installed application: `{"id":..,"api":..}`. */
export interface InstalledApi {
  id: string;
  api: number;
}

const listInstalledNative = native("app.listInstalled") as (
  transport: BoundService,
  contract: string,
  revision: number
) => InstalledApi[] | undefined;

/** Discover verified current installations advertising one exact contract version. */
export function listInstalledApps(
  contract: string,
  revision: number
): InstalledApi[] | undefined {
  return listInstalledNative(apps, contract, revision);
}

const requestInstalledNative = native("app.requestInstalled") as (
  transport: BoundService,
  id: string,
  api: number,
  request: string
) => string | undefined;

/** Send one request to the installed application `id` under contract
    version `api`. The runtime resolves the current installation at call
    time, validates the requested API against the installation metadata and
    the artifact identity, and returns undefined when the installation is
    unavailable. */
export function requestInstalledApp(
  id: string,
  api: number,
  request: string
): string | undefined {
  return requestInstalledNative(apps, id, api, request);
}

const requestContractNative = native("app.requestContract") as (
  transport: BoundService,
  app: InstalledApi,
  contract: string,
  revision: number,
  request: string,
  foreground: boolean
) => string | undefined;

/** Call the current installation only while it advertises the discovered contract.
    Set foreground only for a user's request to open the provider UI. */
export function requestInstalledContract(
  app: InstalledApi,
  contract: string,
  revision: number,
  request: string,
  foreground = false
): string | undefined {
  return requestContractNative(apps, app, contract, revision, request, foreground);
}

export interface InstalledReply {
  state: "pending" | "done" | "unavailable";
  reply?: string;
}

export interface InstalledInvocation {
  poll: () => InstalledReply;
}

const invokeContractNative = native("app.invokeContract") as (
  transport: BoundService,
  app: InstalledApi,
  contract: string,
  revision: number,
  request: string,
  foreground: boolean
) => InstalledInvocation;

/** Begin a request once and poll its receipt on any host. */
export function invokeInstalledContract(
  app: InstalledApi,
  contract: string,
  revision: number,
  request: string,
  foreground = false
): InstalledInvocation {
  return invokeContractNative(apps, app, contract, revision, request, foreground);
}

const installedApiNative = native("app.installedApi") as (
  reply: string | undefined,
  id: string
) => InstalledApi | undefined;

/** Read an identity reply, rejecting another ID or a non-integer API. */
export function installedApi(
  reply: string | undefined,
  id: string
): InstalledApi | undefined {
  return installedApiNative(reply, id);
}
