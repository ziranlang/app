import ziran.Node;
import ziran.Values;

public class Main {
    private static void check(boolean value, String message) {
        if (!value)
            throw new RuntimeException(message);
    }

    private static void failure(Object result, String tag, String code) {
        check(
            Values.equal(Values.get(result, tag), "error"), tag + " must report error");
        check(Values.equal(Values.get(Values.get(result, "error"), "code"), code),
            "named error code");
    }

    public static void main(String[] args) {
        var client = Node.createNodeClient(Node.unavailableTransport,
            Values.record("id", "documents", "api", 1),
            Values.record("owner", "owner-😀", "node", "local-é"));
        failure(Values.method(client, "revision"), "status", "unavailable");
        check(Values.equal(Values.get(Node.transportState, "calls"), 1),
            "revision must call transport once");

        var beforeInvalid = Values.get(Node.transportState, "calls");
        double[] limits = {0, -1, 1.5, Node.nodePageLimit + 1};
        for (double limit : limits) {
            failure(Values.method(client, "list",
                        Values.record("trashed", false, "limit", limit)),
                "status", "invalid");
        }
        check(Values.equal(Values.get(Node.transportState, "calls"), beforeInvalid),
            "invalid limits must not call transport");

        var pick = Values.method(client, "pick");
        failure(Values.method(pick, "poll"), "state", "unavailable");
        check(Values.equal(Values.get(Node.transportState, "calls"),
                  Values.add(beforeInvalid, 1)),
            "pick must call transport once");
        Values.method(pick, "poll");
        check(Values.equal(Values.get(Node.transportState, "calls"),
                  Values.add(beforeInvalid, 1)),
            "finished pick must not call transport again");

        failure(Values.method(client, "trash", "照片/😀?a=1#b", "版本/😀"), "status",
            "unavailable");
        check(Values.equal(Values.get(Node.transportState, "calls"),
                  Values.add(beforeInvalid, 2)),
            "Unicode trash must call transport once");
        System.out.println("PASS: app/node unavailable transport and bounded limits");
    }
}
