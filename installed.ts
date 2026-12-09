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

function version(value: number): boolean {
  return value >= 1 && value <= 2147483647 && Math.floor(value) === value;
}

/** Discover verified current installations advertising one exact contract version. */
export function listInstalledApps(
  contract: string,
  revision: number
): InstalledApi[] | undefined {
  if (!contract.length || contract.length > 127 || !version(revision)) {
    return undefined;
  }
  const reply = apps(JSON.stringify({ discover: contract, version: revision }));
  if (reply === undefined) {
    return undefined;
  }
  const parsed = parseJson(reply);
  if (!parsed.ok || !Array.isArray(parsed.value) || parsed.value.length > 128) {
    return undefined;
  }
  const values = parsed.value as Record<string, unknown>[];
  const installed: InstalledApi[] = [];
  for (let i = 0; i < values.length; i++) {
    const value = values[i];
    if (
      value === null ||
      typeof value !== "object" ||
      typeof value.id !== "string" ||
      typeof value.api !== "number" ||
      !version(value.api)
    ) {
      return undefined;
    }
    installed.push({ id: value.id, api: value.api });
  }
  return installed;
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
  if (!version(api)) {
    return undefined;
  }
  return apps(JSON.stringify({ id, api, request }));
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
  if (!version(app.api) || !version(revision)) {
    return undefined;
  }
  return apps(
    JSON.stringify({
      id: app.id,
      api: app.api,
      contract,
      version: revision,
      request,
      foreground: foreground ? true : undefined
    })
  );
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
  let result: InstalledReply = { state: "unavailable" };
  let invocation = "";
  function accept(text: string | undefined, started: boolean) {
    result = { state: "unavailable" };
    if (text === undefined) {
      return;
    }
    const parsed = parseJson(text);
    if (!parsed.ok || parsed.value === null || typeof parsed.value !== "object") {
      return;
    }
    const value = parsed.value as Record<string, unknown>;
    if (value.state === "done" && typeof value.reply === "string") {
      result = { state: "done", reply: value.reply };
    } else if (value.state === "pending") {
      if (
        started &&
        typeof value.invocation === "string" &&
        value.invocation.length > 0 &&
        value.invocation.length <= 128
      ) {
        invocation = value.invocation;
      }
      if (invocation) {
        result = { state: "pending" };
      }
    }
  }
  if (version(app.api) && version(revision)) {
    accept(
      apps(
        JSON.stringify({
          mode: "start",
          id: app.id,
          api: app.api,
          contract,
          version: revision,
          request,
          foreground: foreground ? true : undefined
        })
      ),
      true
    );
  }
  return {
    poll: () => {
      if (result.state === "pending") {
        accept(apps(JSON.stringify({ mode: "poll", invocation })), false);
      }
      return result;
    }
  };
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
  if (typeof api !== "number" || !version(api)) {
    return undefined;
  }
  return { id, api };
}
