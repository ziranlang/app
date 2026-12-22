local node = require("ziran/app/node")

local calls = 0
local function unavailableTransport(_request)
  calls = calls + 1
  return nil
end

local function failure(result, tag, code)
  assert(result[tag] == "error", tag .. " must report error")
  assert(result.error.code == code, "named error code")
end

local client = node.createNodeClient(
  unavailableTransport,
  table.torecord({ id = "documents", api = 1 }),
  table.torecord({ owner = "owner-😀", node = "local-é" })
)
failure(client.revision(), "status", "unavailable")
assert(calls == 1, "revision must call transport once")

local beforeInvalid = calls
for _, limit in ipairs({ 0, -1, 1.5, node.nodePageLimit + 1 }) do
  failure(client.list(table.torecord({ trashed = false, limit = limit })), "status", "invalid")
end
assert(calls == beforeInvalid, "invalid limits must not call transport")

local pick = client.pick()
failure(pick.poll(), "state", "unavailable")
assert(calls == beforeInvalid + 1, "pick must call transport once")
pick.poll()
assert(calls == beforeInvalid + 1, "finished pick must not call transport again")

failure(client.trash("照片/😀?a=1#b", "版本/😀"), "status", "unavailable")
assert(calls == beforeInvalid + 2, "Unicode trash must call transport once")
print("PASS: app/node unavailable transport and bounded limits")
