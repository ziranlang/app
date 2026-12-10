# Installed application source review

Reviewed on December 9, 2026. `report.json` records the exact module files
reviewed. The TypeScript wrapper produces one request envelope, validates API
numbers and checks returned identities. The separate lifecycle dispatcher
passes typed calls to code supplied by the embedding app. It assumes the
embedding app decides which callers can send lifecycle commands.

The Android client previously trusted the provider's manifest API. It now
checks the provider component and uses one acquired binder for both the
identity probe and request. Invalid types, invalid names, API mismatch and
unavailable providers fail closed. The client bounds encoded request and
reply lengths. Android resolves identity by the declared authority. An app
which legitimately owns that authority can choose its own replies, and the
client has no publisher signature pin. The registered provider must enforce
application-specific permissions before accepting private or mutating calls.
[Android ContentProviderClient](https://developer.android.com/reference/android/content/ContentProviderClient)

Contract discovery uses a self-declared contract name and exact version.
Android enumerates visible providers and retains only exported, uniquely
resolved authorities. Linux and browser discovery use current installation
metadata and verified artifacts. Each host checks the contract again when
it dispatches a request, including after replacement or removal. The
discovery reply is limited to 128 installations. Listing an application
does not grant it access to consumer records or authenticate its publisher.
[Android PackageManager](https://developer.android.com/reference/android/content/pm/PackageManager)

The Android runtime provider class dispatches private calls on the active ZX
activity's main thread and checks that the Binder caller shares its package
signature. The identity probe carries no account data. A foreground request
requires window focus in the consumer, an explicit provider UI declaration and
a successful provider reply before the consumer opens the resolved package's
activity. Applications using another provider class define their own policy.
[Android ContentProvider](https://developer.android.com/reference/android/content/ContentProvider)
[Android activity security](https://developer.android.com/guide/components/activities/secure-bal)

The accompanying Tao browser registry writes artifact bytes before updating
the current pointer. Previously independent documents could both pass the
current-pointer check before either write. A per-ID Web Lock now covers the
check and publication. Refresh jobs cannot replace a newer snapshot with
an older result. All scripts with origin access can write the same storage.
Digest checks catch corruption and partial writes. Publisher authentication
requires a separate trusted distribution channel. The browser's synchronous
interpreter has no per-call CPU deadline. [W3C Web Locks editor’s draft](https://w3c.github.io/web-locks/)

The Tao Linux resolver checks metadata and hashes, refuses symlink final
files and passes the opened executable descriptor to `fexecve`. Executable
providers run with the consumer's Unix permissions. The artifact and current
pointer are writable by the registry owner, so digest checking assumes that
owner is trusted. Linux also accepts portable ZX service providers without
attaching the consumer's capability registry. The interpreter executes them
in the consumer process and has no separate CPU budget. Source reviewed for
these host observations lives in Tao (`src/zx/apps.c`,
`src/platform/web/installed.ts` and `tools/install-app`). Its revision is
tracked in the Tao repository rather than in this module's fingerprints.

The Linux live UI endpoint checks local peer credentials and compares the peer
process executable to the UI file in the current installation. The launcher
verifies the executable digest before opening it. The running provider rechecks
current revision before dispatching. Linux and Android return completed request
receipts synchronously. Browser callers poll a single invocation, which avoids
resending a mutation when its reply is delayed. A missing receipt leaves the
outcome unknown to the consumer. These checks still assume a trusted local
registry owner and trusted same-origin web content.

The Android lifecycle follow-up reviewed `apps/native.c` and
`apps/java/InstalledApps.java` against `1cf12aee`. Discovery and IPC now use
the application context. A foreground open requires an attached, focused
Activity and the pinned provider's positive response. Package metadata,
binder pinning, the identity probe and request limits are checked on the
same paths. The provider remains responsible for caller and account scope
authorization.

Source follow-up at `5073a23`. Compared installed.ts with its prior reviewed
fingerprint. The only source change is the import of fixed host or UI
bindings from the canonical core. The called binding, arguments, and
provider implementations are identical.

The typed native follow-up reviewed the C guest against `5c764a6`.
Identification still reads app identity without invoking locale or frame.
Discovery still bounds the contract to 127 UTF-16 units and the reply to
128 entries, then checks each integer API. Invocation submits the same
envelope once and reuses the initial receipt while pending. The C client
accepts the same terminal replies and continues to use the same apps
service on each host.

Compared 68 exact traces against the previous TypeScript on Linux and
Wasm. The existing Linux registry checks covered upgrades, rejected
metadata and concurrent installations. A private Chromium registry test
covered two revisions, discovery and contract version checks. Android
linked the same installed-app provider for both supported ABIs.

The manifest follow-up at `6363cd32b4dc` verified the description edit.
All other manifest fields and reviewed source fingerprints matched.
