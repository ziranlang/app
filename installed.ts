// Shared installed applications (generic module).

// The native runtime resolves one current installation per stable application
// ID at every service call: it reads the current revision of the shared
// registry, verifies its recorded digest and invokes the exported service of
// the installed artifact through the shared application service binding.
import { parseJson } from "ziran";
import { service } from "ziran/host";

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
  if (api < 1 || api > 2147483647 || Math.floor(api) !== api) {
    return undefined;
  }
  return apps(JSON.stringify({ id, api, request }));
}

/** Read an identity reply, rejecting another ID or a non-integer API. */
export function installedApi(
  reply: string | undefined,
  id: string
): InstalledApi | undefined {
  if (reply === undefined) {
    return undefined;
  }
  const parsed = parseJson(reply);
  if (!parsed.ok || parsed.value === null || typeof parsed.value !== "object") {
    return undefined;
  }
  const value = parsed.value as Record<string, unknown>;
  if (value.id !== id) {
    return undefined;
  }
  const api = value.api;
  if (
    typeof api !== "number" ||
    api < 1 ||
    api > 2147483647 ||
    Math.floor(api) !== api
  ) {
    return undefined;
  }
  return { id, api };
}
