import { print } from "ziran";
import { createNodeClient, nodePageLimit } from "../node.c";

function check(value: boolean, message: string) {
  if (!value) {
    throw new Error(message);
  }
}

function equal(a: unknown, b: unknown, message: string) {
  check(JSON.stringify(a) === JSON.stringify(b), message);
}

const app = { id: "documents", api: 1 };
const scope = { owner: "owner", node: "local" };
let revision = "r1",
  trashed = false,
  calls = 0,
  starts = 0,
  polls = 0;
let pickState = "cancelled",
  malformed = false,
  unavailable = false;
let oversize = false,
  ignoreExpected = false,
  emptyCursor = false;
const history: { [key: string]: string } = {};

function ok(data: unknown): string {
  return JSON.stringify({ status: "ok", data });
}

function failure(status: string, error: string): string {
  return JSON.stringify({ status, error });
}

function transport(request: string): string | undefined {
  calls++;
  if (unavailable) {
    return undefined;
  }
  if (malformed) {
    return "{";
  }
  if (oversize) {
    return " ".repeat(262145);
  }
  const packet = JSON.parse(request);
  if (packet.mode === "poll") {
    polls++;
    check(packet.invocation === "pick-1", "existing receipt identity");
    return JSON.stringify({
      state: "done",
      reply: ok(
        pickState === "cancelled"
          ? { state: "cancelled" }
          : { state: "done", ids: ["café 😀"], revision }
      )
    });
  }
  equal(packet.id, app.id, "installed provider");
  equal(packet.api, app.api, "installed API");
  equal(packet.contract, "org.ziranlang.app.node", "installed contract");
  equal(packet.version, 1, "contract version");
  const envelope = JSON.parse(packet.request);
  equal(envelope.scope, scope, "owner/node scope");
  const input = JSON.parse(envelope.request);
  if (envelope.endpoint === "node.v1.pick") {
    check(packet.mode === "start" && packet.foreground === true, "foreground start");
    starts++;
    return JSON.stringify({ state: "pending", invocation: "pick-1" });
  }
  check(
    packet.mode === undefined && packet.foreground === undefined,
    "synchronous envelope"
  );
  if (envelope.endpoint === "node.v1.revision") {
    return ok({ revision });
  }
  if (envelope.endpoint === "node.v1.list") {
    if (input.cursor !== undefined && !ignoreExpected && input.revision !== revision) {
      return failure("conflict", "snapshot changed");
    }
    if (input.trashed !== trashed) {
      return ok({ ids: [], revision });
    }
    return ok(
      input.cursor === undefined
        ? { ids: ["café 😀"], revision, nextCursor: emptyCursor ? "" : "next" }
        : { ids: ["document-two"], revision }
    );
  }
  if (input.id !== "café 😀") {
    return failure("invalid", "unknown id");
  }
  const operation = envelope.endpoint;
  const key = operation + ":" + input.expectedRevision;
  if (history[key] !== undefined) {
    return ok({ revision: history[key] });
  }
  if (input.expectedRevision !== revision) {
    return failure("conflict", "stale revision");
  }
  check(
    operation === "node.v1.trash" || operation === "node.v1.restore",
    "lifecycle operation"
  );
  trashed = operation === "node.v1.trash";
  revision = revision + "+";
  history[key] = revision;
  return ok({ revision });
}

const client = createNodeClient(transport, app, scope);
equal(client.revision(), { status: "ok", revision: "r1" }, "revision");
const first = client.list({ trashed: false, limit: 1 });
check(first.status === "ok" && first.nextCursor === "next", "first page");
revision = "r2";
const conflict = client.list({ trashed: false, cursor: "next", limit: 1 });
check(
  conflict.status === "error" &&
    conflict.error.code === "conflict" &&
    conflict.error.message === "snapshot changed",
  "paging provider conflict"
);
client.list({ trashed: false, limit: 1 });
revision = "r3";
ignoreExpected = true;
const changed = client.list({ trashed: false, cursor: "next", limit: 1 });
check(
  changed.status === "error" && changed.error.code === "conflict",
  "paging reply revision conflict"
);
ignoreExpected = false;
const page = client.list({ trashed: false, limit: 1 });
const last = client.list({ trashed: false, cursor: "next", limit: 1 });
check(
  page.status === "ok" && last.status === "ok" && last.nextCursor === undefined,
  "last page omission"
);
emptyCursor = true;
const badCursor = client.list({ trashed: false, limit: 1 });
check(
  badCursor.status === "error" && badCursor.error.code === "invalid",
  "empty next cursor rejected"
);
emptyCursor = false;
const beforeInvalid = calls;
for (const limit of [0, -1, 1.5, nodePageLimit + 1]) {
  const result = client.list({ trashed: false, limit });
  check(
    result.status === "error" && result.error.code === "invalid",
    "bounded integer limit"
  );
}
equal(calls, beforeInvalid, "invalid limit sends no request");
const stale = client.trash("café 😀", "r1");
check(stale.status === "error" && stale.error.code === "conflict", "stale revision");
const unknown = client.trash("unknown", "r3");
check(
  unknown.status === "error" &&
    unknown.error.code === "invalid" &&
    unknown.error.message === "unknown id",
  "unknown id diagnostic"
);
equal(client.trash("café 😀", "r3"), { status: "ok", revision: "r3+" }, "trash");
equal(
  client.trash("café 😀", "r3"),
  { status: "ok", revision: "r3+" },
  "same expected revision replay"
);
const trashList = client.list({ trashed: true });
check(trashList.status === "ok" && trashList.ids[0] === "café 😀", "trashed listing");
equal(client.restore("café 😀", "r3+"), { status: "ok", revision: "r3++" }, "restore");
const pick = client.pick();
equal(starts, 1, "pick starts once");
equal(pick.poll(), { state: "cancelled" }, "cancelled pick");
equal(pick.poll(), { state: "cancelled" }, "terminal cancellation cached");
equal(polls, 1, "terminal poll sends nothing");
pickState = "done";
equal(
  client.pick().poll(),
  { state: "done", ids: ["café 😀"], revision: "r3++" },
  "picked IDs"
);
malformed = true;
const invalid = client.revision();
check(
  invalid.status === "error" && invalid.error.code === "invalid",
  "malformed answer"
);
const badPick = client.pick().poll();
check(
  badPick.state === "error" && badPick.error.code === "invalid",
  "malformed receipt"
);
malformed = false;
oversize = true;
const large = client.revision();
check(large.status === "error" && large.error.code === "invalid", "oversized answer");
oversize = false;
unavailable = true;
const absent = client.revision();
check(
  absent.status === "error" && absent.error.code === "unavailable",
  "undefined transport"
);
const absentPick = client.pick().poll();
check(
  absentPick.state === "error" && absentPick.error.code === "unavailable",
  "undefined pick transport"
);
for (const data of [
  null,
  {},
  { ids: [42], revision: "r1" },
  { ids: [], revision: "" },
  { ids: [], revision: "r1", nextCursor: false }
]) {
  const invalidPage = createNodeClient(() => ok(data), app, scope).list({
    trashed: false
  });
  check(
    invalidPage.status === "error" && invalidPage.error.code === "invalid",
    "malformed page is not empty success"
  );
}
for (const answer of ["null", "[]", '{"status":"mystery"}', ok({ revision: "" })]) {
  const invalidRevision = createNodeClient(() => answer, app, scope).revision();
  check(
    invalidRevision.status === "error" && invalidRevision.error.code === "invalid",
    "invalid revision reply"
  );
}
let invalidCalls = 0;
const invalidInput = createNodeClient(
  () => {
    invalidCalls++;
    return undefined;
  },
  app,
  scope
);
const emptyId = invalidInput.restore("", "r1");
const emptyRevision = invalidInput.trash("café 😀", "");
check(
  emptyId.status === "error" &&
    emptyId.error.code === "invalid" &&
    emptyRevision.status === "error" &&
    emptyRevision.error.code === "invalid",
  "invalid lifecycle arguments"
);
equal(invalidCalls, 0, "invalid lifecycle arguments send nothing");
print("PASS: app/node installed-envelope lifecycle, paging, pick and named errors");
