# Node API conformance examples

These six frontend sources call the existing C99 `createNodeClient` exported by
`ziran/app/node`. The implementation is `modules/app/node-core.c`, exposed through
the typed `modules/app/node.c` entry, under the app module's BSD-3-Clause license.
The examples reuse that implementation; they contain assertions and input
conversion only.

Every source uses an explicit synthetic transport that returns undefined. Lua
uses `nil`; Python uses the binding's `undefinedValue`, because Python `None`
represents null. Java passes the binding's `unavailableTransport` function value.
That fixture only increments `transportState.calls` and returns undefined.
No provider, installed service, filesystem, or network is contacted.

The same scenario asserts:

- `revision()` returns `status: "error"`, code `unavailable`, with one transport call.
- Limits `0`, `-1`, `1.5`, and `nodePageLimit + 1` return code `invalid` without
  calling transport.
- `pick().poll()` returns `state: "error"`, code `unavailable`; polling the finished
  pick again makes no additional transport call.
- Unicode scope values and opaque photo/revision identifiers containing `😀`
  reach transport and receive the same named unavailable error.

Each successful execution is expected to print exactly:

```text
PASS: app/node unavailable transport and bounded limits
```

`main.ts`, `main.js`, `main.c`, and `main.lua` use the canonical module entry
directly. Following `examples/core/app`, Python imports the adjacent `binding.c`,
and Java uses `java.bindings`. Both reuse the existing
`examples/python-libs/values.c` record and dynamic method helpers. The binding
forwards the canonical node exports without implementing the node protocol.

From the SDK root, generate declarations with
`npm run bindings -- modules/app`, then run each source with `./ziran run`.
Compare its output with the line above. These fixtures exercise the portable
client contract; they do not verify an installed provider or deployment.
