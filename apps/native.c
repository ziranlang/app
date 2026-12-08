/* Installed shared applications on Android.

   Android has no shared filesystem registry: every application keeps its
   own private data directory, so the POSIX installed-application resolver
   cannot see installations owned by other applications. The generic
   contract stays the same - one service named "apps" carrying
   {id,api,request} envelopes - but on Android the envelope is forwarded to
   the InstalledApps Java helper, which resolves the named installed
   application through the package manager and invokes its exported service
   capability over IPC. A missing capability, an API mismatch or any IPC
   failure reports unavailable; there is no fallback provider. */

#include "../../host/android.h"

static ZxValue call(ZxRuntime *r, void *state, ZxValue request) {
  return zx_java_call(r, state, request);
}

void zx_installed_apps_prepare(ZxRuntime *r, void *platform) {
  zx_register_service(r, "apps", call,
                      zx_java_service(platform, "com/ziran/modules/InstalledApps"),
                      zx_java_dispose);
}
