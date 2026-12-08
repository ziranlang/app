# Installed application source review

Reviewed on December 8, 2026. `report.json` records the exact module files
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
