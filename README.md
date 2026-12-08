# Installed applications

One shared installation per stable application ID serves every running Tao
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
application calls. `protocol.ts` holds the optional
application lifecycle protocol (identify, frame, command, save, back) used
between a rendering host and an embedded application; it is independent of
the registry resolution below.

## Registry layout

The shared registry root is `ZIRAN_APPS_ROOT`, otherwise
`$XDG_DATA_HOME/ziran/apps`, otherwise `~/.local/share/ziran/apps`:

    <root>/<id>/current                  symlink to revisions/<sequence>
    <root>/<id>/revisions/<seq>/artifact.zx
    <root>/<id>/revisions/<seq>/install.json

`install.json` carries `id`, `api`, `sequence`, `artifact` and `sha256`. The
deployment script `tools/install-app` builds the application image, validates
it against the manifest and the service export convention, and replaces the
installation atomically:

- The manifest `[app]` table carries the stable `id`, service `source`, offered
  `api` and monotonic `sequence`. IDs begin with a lowercase ASCII letter and
  contain up to 63 lowercase ASCII letters, digits or hyphens.
- The image must export `CamelCase(id) + "Service"` from its root module
  (`dew` exports `DewService`). The export takes one string request and
  returns one string response.
- A lower sequence is rejected as a downgrade. The same sequence is accepted
  only with the identical artifact digest and metadata; different content is
  rejected as a conflict. A higher sequence replaces the pointer atomically
  with a symlink rename, so readers always see one complete revision.
- An artifact whose bytes stop matching the recorded digest is reported
  unavailable instead of executed.

At call time the runtime re-reads the current pointer, verifies the digest,
loads the artifact into an isolated interpreted runtime and invokes the
export. The installed application sees no UI, data or network host of the
calling process and cannot resolve further installed applications. Missing or
broken installations return undefined; failures are printed once per call to
stderr.

## Platform limits

- Native desktop: full support, including ahead-of-time compiled consumers,
  which interpret only the portable installed artifact.
- Android: application sandboxes share no writable registry and no shared
  resolver is wired there yet, so installed applications are unsupported on
  Android pending a shared-registry implementation. There is no bundled copy
  substitute: the service is simply unavailable.
- Browser: there is no shared filesystem and no process boundary to resolve
  across, so installed applications are unsupported in the browser pending an
  implementation with a real shared store. There is no bundled copy
  substitute: `service()` keeps the page's own providers only.
