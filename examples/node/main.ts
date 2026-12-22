import { print } from "ziran";
import { createNodeClient, nodePageLimit } from "ziran/app/node";

function check(value: boolean, message: string) {
  if (!value) {
    throw new Error(message);
  }
}

let calls = 0;

function unavailableTransport(_request: string): string | undefined {
  calls++;
  return undefined;
}

const client = createNodeClient(
  unavailableTransport,
  { id: "documents", api: 1 },
  { owner: "owner-😀", node: "local-é" }
);
const revision = client.revision();
check(
  revision.status === "error" && revision.error.code === "unavailable",
  "revision must report unavailable"
);
check(calls === 1, "revision must call transport once");

const beforeInvalid = calls;
for (const limit of [0, -1, 1.5, nodePageLimit + 1]) {
  const page = client.list({ trashed: false, limit });
  check(
    page.status === "error" && page.error.code === "invalid",
    "invalid limit must report invalid"
  );
}
check(calls === beforeInvalid, "invalid limits must not call transport");

const pick = client.pick();
const result = pick.poll();
check(
  result.state === "error" && result.error.code === "unavailable",
  "pick.poll must report unavailable"
);
check(calls === beforeInvalid + 1, "pick must call transport once");
pick.poll();
check(calls === beforeInvalid + 1, "finished pick must not call transport again");

const trashed = client.trash("照片/😀?a=1#b", "版本/😀");
check(
  trashed.status === "error" && trashed.error.code === "unavailable",
  "opaque Unicode identifiers must reach unavailable transport"
);
check(calls === beforeInvalid + 2, "Unicode trash must call transport once");
print("PASS: app/node unavailable transport and bounded limits");
