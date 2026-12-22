# Installed applications

## Node lifecycle

`ziran/app/node` adds a C99 client for the installed contract
`org.ziranlang.app.node`, version 1. Use
`createNodeClient(service("apps"), discoveredProvider, {owner, node})`, where
`discoveredProvider` is the `{id, api}` from `listInstalledApps`. The transport
argument selects that existing installed-app service explicitly; it never
selects another registry, backend or runtime. Files, document attachments and
media collections can share this contract. IDs and revisions are opaque strings;
the module contains no item schema or asset types. Compression remains with its
own module.

`revision()`, `trash(id, expectedRevision)` and
`restore(id, expectedRevision)` return `{status:"ok", revision}` or
`{status:"error", error:{code, message}}`. Error codes are `unavailable`,
`conflict` and `invalid`, preserving the provider's message. Undefined transport
answers are unavailable. Malformed, oversized and structurally invalid answers
are invalid. No failed operation returns an empty success.

`list({trashed, cursor?, limit?})` returns `{status:"ok", ids, revision,
nextCursor?}` or the same error shape. The default limit is 128; `nodePageLimit`
is 256. Noninteger limits and values outside 1–256 fail before sending. The last
page omits `nextCursor`; an empty cursor is invalid. Each client tracks one
continuation chain, including its trash selection and revision. A continuation
sends that revision to the provider. A revision change between pages returns
`conflict`, including when a provider sends a mismatched successful revision;
the caller starts a new listing without a cursor. IDs, revisions, cursors and
scope fields are limited to 512 characters, and each answer to 262144 characters.

`pick().poll()` returns exactly one of `{state:"pending"}`,
`{state:"done", ids, revision}`, `{state:"cancelled"}`, or
`{state:"error", error:{code,message}}`. Pick starts one foreground installed
invocation and polls its existing receipt. Terminal results are cached; polling
a cancelled request neither opens another chooser nor returns an empty success.

Provider requests use the existing installed-app envelope and a string body
`{endpoint:"node.v1.<operation>", scope:{owner,node}, request:<JSON string>}`.
Operations are `revision`, `list`, `trash`, `restore` and `pick`. Successful
provider replies use the existing RPC `{status:"ok",data:...}` format. Error
replies use `{status:<code>,error:<nonempty message>}`. Pick's data is either
`{state:"done",ids,revision}` or `{state:"cancelled"}`. Providers enforce
authorization, atomic revision checks, unknown IDs (`invalid`), and durable
idempotency only for the same operation, ID and expected revision. Trash and
restore never delete permanently; this API has no permanent delete operation.

Reuse decision: inspected this module's BSD-3-Clause `client.c`, `installed.ts`,
`protocol.ts` and links adapters, plus `ziran/rpc/reply.c` at the dependency
revision below. `node-core.c` calls the existing installed contract sender and
invocation receipt implementation; RPC owns status and revision decoding. A
bounded guard distinguishes invalid replies before the legacy receipt decoder
can reduce them to unavailable. There is no new transport or host provider.
The portable scenario in `tests/node.ts` covers revision conflicts, paging,
trash/restore, cancellation, malformed and undefined replies and unknown IDs.
From the SDK root, run `python3 modules/app/tests/run-node.py --output PATH`
with an output directory outside the SDK to execute that scenario as ZX,
native code and the web target. The receipt binds those runs to the compiler
and source hashes. Source-only review is not runtime verification. Six frontend
examples are in `examples/node`.

One shared installation per stable application ID serves every running
application. The artifact is not bundled into consumers; the native runtime
resolves the current installation at each service call.

`installed.ts` is generic and carries no per-application identities: it
binds the literal service `apps` once and exports
`requestInstalledApp(id, api, request)`, which sends one envelope
`{"id":..,"api":..,"request":..}` to the runtime. The runtime resolves
the envelope's application ID against the shared registry at call time,
validates the requested API against the installation metadata and the
artifact identity, and invokes the exported service. An installation whose
export answers another API, or an envelope asking for another API version,
reports unavailable. Replies pass through `installedApi`, which rejects
another ID and non-integer APIs; consumers treat an undefined reply as an
unavailable service. The application ID `apps` is reserved for this entry
point and rejected by the deployment script. Use this entry point for installed
application calls. `protocol.ts` holds the
application lifecycle protocol (identify, frame, command, save, back) used
between a rendering host and an embedded application; it is independent of
the registry resolution below.

Providers can advertise named contracts independently of their service API.
`listInstalledApps(contract, version)` returns the current installations with
that exact contract version after validating each installation and its service
identity. `requestInstalledContract(app, contract, version, request)` checks
the advertised contract again before forwarding the request. Consumers use
the provider ID returned by discovery and the same string service envelope
for every platform. Providers enforce authorization for their own data and
commands.

On Android, `launchableApps()` lists enabled launcher apps other than the caller
in device display order. Pass a list of package names to resolve just those
shortcuts. Call `launchApp(packageName)` from a foreground user gesture. It
resolves the current launcher activity again and returns false if unavailable.
The launcher carries no provider request, record, account or completion event.

## Registry layout

The shared registry root is `ZIRAN_APPS_ROOT`, otherwise
`$XDG_DATA_HOME/ziran/apps`, otherwise `~/.local/share/ziran/apps`:

    <root>/<id>/current                  symlink to revisions/<sequence>
    <root>/<id>/revisions/<seq>/artifact.zx
    <root>/<id>/revisions/<seq>/install.json
    <root>/<id>/revisions/<seq>/service    optional Linux executable

`install.json` carries `id`, `api`, `sequence`, `artifact` and `sha256`. The
deployment script `tools/install-app` builds the application image, validates
it against the manifest and the service export convention, and replaces the
installation atomically:

- The manifest `[app]` table carries the stable `id`, service `source`, offered
  `api`, monotonic `sequence` and optional Linux `service` executable. IDs begin with a lowercase ASCII letter and
  contain up to 63 lowercase ASCII letters, digits or hyphens.
- An optional `[capabilities]` table maps contract IDs to positive integer
  versions, for example `org.example.photos = 1`. The installer stores the
  mapping in the revision's `capabilities` object. Contract IDs begin with a
  lowercase letter and use lowercase ASCII letters, digits, hyphens and dots.
- The image must export `CamelCase(id) + "Service"` from its root module
  (`dew` exports `DewService`). The export takes one string request and
  returns one string response.
- A lower sequence is rejected as a downgrade. The same sequence is accepted
  only with the identical artifact digest and metadata; different content is
  rejected as a conflict. A higher sequence replaces the pointer atomically
  with a symlink rename, so readers always see one complete revision.
- An artifact whose bytes stop matching the recorded digest is reported
  unavailable instead of executed.

At call time the Linux runtime re-reads the current pointer and verifies the
digest of the selected provider. Image providers run in an isolated
interpreter without the UI, data or network host of the calling process.
An installed executable runs with the consumer's operating-system user
permissions in a separate process. Install executable providers you trust
under the same account. Missing or broken installations return undefined.

## Platform limits

- Linux desktop: both image and executable providers, including calls from ahead-of-time compiled consumers.
- Android: supported through IPC; see the Android contract below.
- Browser: `tools/apps` resolves the installed provider through the shared
  store of a secure origin. Cache Storage holds the immutable artifact and
  current pointer, Web Locks serialize revision changes, and BroadcastChannel
  refreshes open consumer pages. Different origins have independent stores.

## Android contract

Android sandboxes share no writable registry, so the shared installation is
the installed application itself. The owning application exposes its service
capability as one exported `ContentProvider` per stable application ID:

- Provider authority `org.ziranlang.installedapp.<id>` (for Dew:
  `org.ziranlang.installedapp.dew`). Android rejects a second installation of
  the same authority, so one installed application per stable ID is enforced
  by the operating system.
- Provider meta-data `org.ziranlang.installed-api`: the integer API version
  the capability serves.
- Optional provider meta-data `org.ziranlang.installed-contract.<contract>`:
  the integer version of an advertised contract.
- Consumer call: method `org.ziranlang.installedapp.request`, argument is the
  request string, extras carry `id` and `api`. The reply Bundle carries the
  reply string in the `reply` key.

The consumer side lives in `modules/app/apps` (`service.json` for the
reserved `apps` service name, `native.c`, `java/InstalledApps.java`). It
resolves the named installed application through the package manager at
every call, compares the declared API with the requested contract version,
and confirms the exact provider component declares the same authority.
An identity probe and the request use the same acquired binder. A missing
capability, a mismatched identity or API, or any IPC failure reports
unavailable. The registry client can discover and call providers using the
application context. A foreground open also requires a focused Activity in
the calling app and an accepted response from the provider. The Android
compiler links this client for consumer images that
declare the reserved `apps` service. Resolving arbitrary stable IDs at call time requires
`android.permission.QUERY_ALL_PACKAGES` on Android 11 and newer, so the
descriptor declares it and only consumers that link the client carry it.
Store-distributed consumers may instead list every used authority under
`<queries>` in their own manifest.

`tests/android/run.sh` builds two consumers with the client and a control
build without it, and checks that the client, its visibility permission and
the native reference are linked only in the consumer builds. The
on-device leg installs `android/build/consumer-a.apk` and
`android/build/consumer-b.apk` on the coordinated device, launches each and
reads the rendered calls back: without the shared application every line
reads `unavailable`; with it installed the same lines report the shared
application's replies.

## Browser

A browser consumer automatically links the reserved `apps` binding. Its
registry stores revisions and a current revision pointer in the origin's Cache
Storage. Same-origin documents share installs and receive updates over a
BroadcastChannel. A provider that needs browser host APIs can publish one
trusted same-origin module with an independently verified digest. The install
format and example are documented in Ziran's `tools/apps/README.md`.
The optional `capabilities` object follows the same contract IDs and version
rules as the Linux install record.

## Shared links v1

Import `ziran/app/links`. The portable C99 implementation in `links-core.c`
provides validation, wire codecs, provider registration, scoped services and
session editing. `links-installed.c` discovers installed providers and polls
requests through the existing app host interface. `links.c` registers typed
exports; `links.ts` reexports them without implementing protocol behavior.
`links.types.d.ts` supplies shared contracts and generated `links.d.ts` supplies
the public declarations. There is no application dependency.

The installed contract remains `xyz.waozi.habits.links`, version 1. Its endpoint
names remain `habits.v1.links.describe`, `habits.v1.links.read`,
`habits.v1.links.edit`, `habits.v1.links.edit-result`, and `habits.v1.links.open`.
These legacy names are stable ABI identifiers. JSON property ordering, omitted
optional fields, old numeric-source open requests and reply bytes are preserved.

`createLinkRegistry(current, committed)` returns `register` and `store`.
Registration returns an unregister callback or undefined for invalid/duplicate
identity or nonzero source. Multiple source-zero providers are distinguished by
app ID. Composite revisions are opaque provider-registration/data snapshots.
Named edits check only their provider snapshot; unnamed edits check the whole
snapshot and ambiguous row ownership conflicts. A replaced registration cannot
reuse an old revision. Successful edits notify `committed`; polls check `current`.

`createLinkService(id, current)` returns a string service for the active provider
and `{owner,node}` scope. Every data operation requires both scope fields to
match. Its bounded 32-receipt ring preserves exact request replay, rejects
changed content for an existing edit ID, polls pending receipts, blocks new work
behind the most recent pending edit and evicts old settled receipts. Provider
identity changes reset receipts. Immediate unavailable edits are not cached.
Each provider remains responsible for its own durable write and revision check.

`installedLinks(registry, scope, sourceForApp?)` discovers the exact contract.
The optional identity policy callback belongs to the consumer; the default
accepts source zero. `frame`, `refresh`, and `release` manage registration and
polling. `linkStore(call)` adapts a synchronous endpoint transport. Missing
providers and unavailable operations remain unavailable.

Generic `canEditSession`, `sessionChange` and `roundSeconds` use explicit target
views and editable flags. Unknown views fail closed; applications can normalize
old stored masks before calling them. Round text remains 1–999 ASCII digits.

Reuse decision: the original BSD-3-Clause Habits v1 contracts/providers/wire/service
at c95e50de9b3d755ec779ec4423a2632fecf87b54 were inspected alongside the SDK
app client, JSON object operations and RPC reply implementation. The project
specific wire/state semantics are ported rather than replaced by another IPC
protocol. Existing public `ziran/rpc/reply` owns status/revision reply decoding;
ZX JSON and shared value operations own parsing, serialization and shallow copies.
No platform library or new host I/O is needed. Original attribution and terms
are retained in `links.LICENSE`. The SDK differential fixture records the exact
original source hashes and import-only adaptations.

Build this SDK module with the sibling `modules/rpc` checkout at the exact
revision in `zx-package.json`. Both C adapters import `../rpc/reply.ts`, the
source of the public `ziran/rpc/reply` entry. Run `npm run bindings -- modules/app`
from the SDK to generate declarations. Consumer projects install the published
packages with their own `ziran.toml` and `ziran.lock`.
