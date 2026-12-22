import binding as node

calls = 0


def unavailable_transport(_request):
    global calls
    calls += 1
    return node.undefinedValue


def failure(result, tag, code):
    assert getattr(result, tag) == "error", tag + " must report error"
    assert result.error.code == code, "named error code"


client = node.createNodeClient(
    unavailable_transport,
    node.record("id", "documents", "api", 1),
    node.record("owner", "owner-😀", "node", "local-é"),
)
failure(client.revision(), "status", "unavailable")
assert calls == 1, "revision must call transport once"

before_invalid = calls
for limit in [0, -1, 1.5, node.nodePageLimit + 1]:
    failure(client.list(node.record("trashed", False, "limit", limit)), "status", "invalid")
assert calls == before_invalid, "invalid limits must not call transport"

pick = client.pick()
failure(pick.poll(), "state", "unavailable")
assert calls == before_invalid + 1, "pick must call transport once"
pick.poll()
assert calls == before_invalid + 1, "finished pick must not call transport again"

failure(client.trash("照片/😀?a=1#b", "版本/😀"), "status", "unavailable")
assert calls == before_invalid + 2, "Unicode trash must call transport once"
print("PASS: app/node unavailable transport and bounded limits")
