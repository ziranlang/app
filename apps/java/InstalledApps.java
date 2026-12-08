package com.ziran.modules;

import android.app.Activity;
import android.content.ComponentName;
import android.content.ContentProviderClient;
import android.content.Context;
import android.content.pm.PackageManager;
import android.content.pm.ProviderInfo;
import android.net.Uri;
import android.os.Bundle;
import java.nio.charset.StandardCharsets;
import org.json.JSONObject;

/**
   Generic client for installed shared applications.

   One exported ContentProvider per stable application ID is the shared
   application's service capability on Android. The owning application
   declares the provider authority org.ziranlang.installedapp.<id> together
   with the integer meta-data org.ziranlang.installed-api. A consumer
   resolves the named installed application at call time, rejects a
   declared API that differs from the requested contract version and sends
   the request through the method org.ziranlang.installedapp.request with
   the request string as the argument and {id, api} extras. The reply
   Bundle carries the reply string in the "reply" key. A missing
   capability, an API mismatch or any IPC failure reports unavailable;
   there is no fallback provider.
 */
public final class InstalledApps {
    private static final String AUTHORITY_PREFIX = "org.ziranlang.installedapp.";
    private static final String API_META_DATA = "org.ziranlang.installed-api";
    private static final String METHOD = "org.ziranlang.installedapp.request";
    private static final String REPLY_KEY = "reply";
    private static final int MESSAGE_LIMIT = 1024 * 1024;
    private static final int IDENTITY_LIMIT = 4096;

    private final Context context;

    public InstalledApps(Activity activity) {
        context = activity.getApplicationContext();
    }

    public String call(String request) {
        if (!fits(request, MESSAGE_LIMIT)) {
            return null;
        }
        try {
            JSONObject envelope = new JSONObject(request);
            Object rawId = envelope.opt("id");
            Object rawApi = envelope.opt("api");
            Object body = envelope.opt("request");
            if (!(rawId instanceof String) || !(rawApi instanceof Integer)
                || !(body instanceof String)) {
                return null;
            }
            String id = (String) rawId;
            int api = (Integer) rawApi;
            if (id.length() > 63 || !id.matches("[a-z][a-z0-9-]*") || id.equals("apps")
                || api < 1) {
                return null;
            }
            PackageManager packages = context.getPackageManager();
            ProviderInfo provider = packages.resolveContentProvider(
                AUTHORITY_PREFIX + id, PackageManager.GET_META_DATA);
            if (provider == null || provider.packageName == null
                || provider.name == null) {
                return null;
            }
            // Confirm the component still declares this authority and contract.
            ProviderInfo pinned = packages.getProviderInfo(
                new ComponentName(provider.packageName, provider.name),
                PackageManager.GET_META_DATA);
            if (pinned == null || !pinned.exported || pinned.metaData == null
                || !(AUTHORITY_PREFIX + id).equals(pinned.authority)) {
                return null;
            }
            int declared = pinned.metaData.getInt(API_META_DATA, 0);
            if (declared != api) {
                return null;
            }
            Bundle extras = new Bundle();
            extras.putString("id", id);
            extras.putInt("api", api);
            Uri address = Uri.parse("content://" + AUTHORITY_PREFIX + id);
            ContentProviderClient client =
                context.getContentResolver().acquireUnstableContentProviderClient(
                    address);
            if (client == null) {
                return null;
            }
            try {
                String identity =
                    reply(client.call(METHOD, "api", extras), IDENTITY_LIMIT);
                if (identity == null) {
                    return null;
                }
                JSONObject actual = new JSONObject(identity);
                if (!id.equals(actual.opt("id"))
                    || !Integer.valueOf(api).equals(actual.opt("api"))) {
                    return null;
                }
                return body.equals("api")
                    ? identity
                    : reply(client.call(METHOD, (String) body, extras), MESSAGE_LIMIT);
            } finally {
                client.release();
            }
        } catch (Exception failure) {
            return null;
        }
    }

    private static boolean fits(String text, int limit) {
        return text != null && text.length() <= limit
            && text.getBytes(StandardCharsets.UTF_8).length <= limit;
    }

    private static String reply(Bundle answer, int limit) {
        String text = answer == null ? null : answer.getString(REPLY_KEY);
        return fits(text, limit) ? text : null;
    }

    public void close() {
    }
}
