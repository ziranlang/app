// Shared installed applications (generic module).

// The native runtime resolves one current installation per stable application
// ID at every service call: it reads the current revision of the shared
// registry, verifies its recorded digest and invokes the exported service of
// the installed artifact through the shared application service binding.
import { service } from "ziran";
import {
  zx_app_installed_api,
  zx_app_invoke_contract,
  zx_app_list_installed,
  zx_app_launchers,
  zx_app_launch,
  zx_app_request_contract,
  zx_app_request_installed
} from "./client.c";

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

export interface LaunchableApp {
  packageName: string;
  label: string;
}

/** Android launcher entries for the user. Omit packages only for a chooser. */
export function launchableApps(packages?: string[]): LaunchableApp[] | undefined {
  return zx_app_launchers(apps, packages) as LaunchableApp[] | undefined;
}

/** Open a launcher entry from a foreground user gesture, without a service request. */
export function launchApp(packageName: string): boolean {
  return zx_app_launch(apps, packageName) as boolean;
}

/** Discover verified current installations advertising one exact contract version. */
export function listInstalledApps(
  contract: string,
  revision: number
): InstalledApi[] | undefined {
  return zx_app_list_installed(apps, contract, revision) as InstalledApi[] | undefined;
}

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
  return zx_app_request_installed(apps, id, api, request) as string | undefined;
}

/** Call the current installation only while it advertises the discovered contract.
    Set foreground only for a user's request to open the provider UI. */
export function requestInstalledContract(
  app: InstalledApi,
  contract: string,
  revision: number,
  request: string,
  foreground = false
): string | undefined {
  return zx_app_request_contract(apps, app, contract, revision, request, foreground) as
    string | undefined;
}

export interface InstalledReply {
  state: "pending" | "done" | "unavailable";
  reply?: string;
}

export interface InstalledInvocation {
  poll: () => InstalledReply;
}

/** Begin a request once and poll its receipt on any host. */
export function invokeInstalledContract(
  app: InstalledApi,
  contract: string,
  revision: number,
  request: string,
  foreground = false
): InstalledInvocation {
  return zx_app_invoke_contract(
    apps,
    app,
    contract,
    revision,
    request,
    foreground
  ) as InstalledInvocation;
}

/** Read an identity reply, rejecting another ID or a non-integer API. */
export function installedApi(
  reply: string | undefined,
  id: string
): InstalledApi | undefined {
  return zx_app_installed_api(reply, id) as InstalledApi | undefined;
}
