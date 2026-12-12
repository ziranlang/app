package com.ziran.modules;

import android.app.Activity;
import android.content.ComponentName;
import android.content.ContentProviderClient;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.content.pm.ProviderInfo;
import android.content.pm.ResolveInfo;
import android.net.Uri;
import android.os.Bundle;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;
import java.util.concurrent.atomic.AtomicReference;
import java.util.regex.Pattern;
import org.json.JSONArray;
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
    private static final String CONTRACT_PREFIX = "org.ziranlang.installed-contract.";
    private static final String UI_META_DATA = "org.ziranlang.installed-ui";
    private static final String METHOD = "org.ziranlang.installedapp.request";
    private static final String REPLY_KEY = "reply";
    private static final int MESSAGE_LIMIT = 1024 * 1024;
    private static final int IDENTITY_LIMIT = 4096;
    private static final int DISCOVERY_LIMIT = 128;
    private static final Pattern APP_ID = Pattern.compile("[a-z][a-z0-9-]{0,62}");
    private static final Pattern CONTRACT_ID =
        Pattern.compile("[a-z][a-z0-9.-]{0,126}");

    private final Context context;
    private final AtomicReference<Activity> window;

    public InstalledApps(Context context, AtomicReference<Activity> window) {
        this.context = context;
        this.window = window;
    }

    public String call(String request) {
        if (!fits(request, MESSAGE_LIMIT)) {
            return null;
        }
        try {
            JSONObject envelope = new JSONObject(request);
            Object discovered = envelope.opt("discover");
            Object contract = envelope.opt("contract");
            Object version = envelope.opt("version");
            if (discovered != null) {
                return validContract(discovered, version)
                    ? discover((String) discovered, (Integer) version)
                    : null;
            }
            Object mode = envelope.opt("mode");
            if ("launchers".equals(mode)) {
                return launchers(envelope.optJSONArray("packages"));
            }
            if ("launch".equals(mode)) {
                return launch(envelope.getString("packageName"));
            }
            if ("poll".equals(mode)) {
                return "{\"state\":\"unavailable\"}";
            }
            if (mode != null && !"start".equals(mode)) {
                return null;
            }
            Object rawId = envelope.opt("id");
            Object rawApi = envelope.opt("api");
            Object body = envelope.opt("request");
            if (!(rawId instanceof String) || !(rawApi instanceof Integer)
                || !(body instanceof String) || !validId((String) rawId)
                || (Integer) rawApi < 1
                || (contract != null && !validContract(contract, version))) {
                return null;
            }
            String result = invoke((String) rawId, (Integer) rawApi, (String) body,
                (String) contract, contract == null ? 0 : (Integer) version,
                Boolean.TRUE.equals(envelope.opt("foreground")));
            if (mode == null) {
                return result;
            }
            return result == null
                ? "{\"state\":\"unavailable\"}"
                : new JSONObject().put("state", "done").put("reply", result).toString();
        } catch (Exception failure) {
            return null;
        }
    }

    // A launcher entry never implies a service contract or access to its data.
    private List<ResolveInfo> entries(String name) {
        Intent intent =
            new Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_LAUNCHER);
        if (name != null) {
            intent.setPackage(name);
        }
        List<ResolveInfo> result = new ArrayList<>();
        for (ResolveInfo info :
            context.getPackageManager().queryIntentActivities(intent, 0)) {
            if (info.activityInfo != null && info.activityInfo.exported
                && !context.getPackageName().equals(info.activityInfo.packageName)
                && (name == null || name.equals(info.activityInfo.packageName))) {
                result.add(info);
            }
        }
        return result;
    }

    private String launchers(JSONArray names) throws Exception {
        PackageManager packages = context.getPackageManager();
        List<ResolveInfo> found = new ArrayList<>();
        if (names == null) {
            found = entries(null);
        } else {
            for (int i = 0; i < names.length(); i++) {
                found.addAll(entries(names.getString(i)));
            }
        }
        HashSet<String> seen = new HashSet<>();
        List<ResolveInfo> apps = new ArrayList<>();
        for (ResolveInfo info : found) {
            if (seen.add(info.activityInfo.packageName)) {
                apps.add(info);
            }
        }
        Collections.sort(apps, new ResolveInfo.DisplayNameComparator(packages));
        JSONArray result = new JSONArray();
        for (ResolveInfo info : apps) {
            result.put(new JSONObject()
                    .put("packageName", info.activityInfo.packageName)
                    .put("label", info.loadLabel(packages).toString()));
        }
        String json = result.toString();
        return fits(json, MESSAGE_LIMIT) ? json : null;
    }

    private String launch(String name) {
        Activity activity = window.get();
        if (name.isEmpty() || activity == null || !activity.hasWindowFocus()) {
            return null;
        }
        List<ResolveInfo> apps = entries(name);
        if (apps.isEmpty()) {
            return null;
        }
        ComponentName component =
            new ComponentName(name, apps.get(0).activityInfo.name);
        activity.startActivity(Intent.makeMainActivity(component).addFlags(
            Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_RESET_TASK_IF_NEEDED));
        return "ok";
    }

    private static boolean validId(String id) {
        return APP_ID.matcher(id).matches() && !id.equals("apps");
    }

    private static boolean validContract(Object id, Object version) {
        return id instanceof String && CONTRACT_ID.matcher((String) id).matches()
            && version instanceof Integer && (Integer) version > 0;
    }

    private String discover(String contract, int version) throws Exception {
        PackageManager packages = context.getPackageManager();
        List<ProviderInfo> providers =
            packages.queryContentProviders(null, 0, PackageManager.GET_META_DATA);
        Map<String, Integer> matches = new TreeMap<>();
        if (providers != null) {
            for (ProviderInfo provider : providers) {
                String authority = provider.authority;
                if (!provider.exported || authority == null
                    || !authority.startsWith(AUTHORITY_PREFIX)
                    || provider.metaData == null
                    || provider.metaData.getInt(CONTRACT_PREFIX + contract)
                        != version) {
                    continue;
                }
                String id = authority.substring(AUTHORITY_PREFIX.length());
                int api = provider.metaData.getInt(API_META_DATA, 0);
                if (!validId(id) || api < 1) {
                    continue;
                }
                try {
                    if (invoke(id, api, "api", contract, version, false) != null) {
                        matches.put(id, api);
                        if (matches.size() > DISCOVERY_LIMIT) {
                            return null;
                        }
                    }
                } catch (Exception unavailable) {
                    // A provider can disappear or reject IPC while it is being
                    // replaced.
                }
            }
        }
        JSONArray result = new JSONArray();
        for (Map.Entry<String, Integer> match : matches.entrySet()) {
            result.put(new JSONObject()
                    .put("id", match.getKey())
                    .put("api", match.getValue()));
        }
        return result.toString();
    }

    private String invoke(String id, int api, String body, String contract, int version,
        boolean foreground) throws Exception {
        PackageManager packages = context.getPackageManager();
        ProviderInfo provider = packages.resolveContentProvider(
            AUTHORITY_PREFIX + id, PackageManager.GET_META_DATA);
        if (provider == null || provider.packageName == null || provider.name == null) {
            return null;
        }
        // Revalidate metadata independently of any discovery snapshot.
        ProviderInfo pinned = packages.getProviderInfo(
            new ComponentName(provider.packageName, provider.name),
            PackageManager.GET_META_DATA);
        if (pinned == null || !pinned.exported || pinned.metaData == null
            || !(AUTHORITY_PREFIX + id).equals(pinned.authority)
            || pinned.metaData.getInt(API_META_DATA, 0) != api
            || (contract != null
                && pinned.metaData.getInt(CONTRACT_PREFIX + contract, 0) != version)) {
            return null;
        }
        Bundle extras = new Bundle();
        extras.putString("id", id);
        extras.putInt("api", api);
        Uri address = Uri.parse("content://" + AUTHORITY_PREFIX + id);
        ContentProviderClient client =
            context.getContentResolver().acquireUnstableContentProviderClient(address);
        if (client == null) {
            return null;
        }
        try {
            String identity = reply(client.call(METHOD, "api", extras), IDENTITY_LIMIT);
            if (identity == null) {
                return null;
            }
            JSONObject actual = new JSONObject(identity);
            if (!id.equals(actual.opt("id"))
                || !Integer.valueOf(api).equals(actual.opt("api"))) {
                return null;
            }
            if (body.equals("api")) {
                return identity;
            }
            boolean showActivity =
                foreground && pinned.metaData.getBoolean(UI_META_DATA);
            Activity activity = window.get();
            if (showActivity && (activity == null || !activity.hasWindowFocus())) {
                return null;
            }
            String result = reply(client.call(METHOD, body, extras), MESSAGE_LIMIT);
            if (showActivity && result != null
                && "ok".equals(new JSONObject(result).opt("status"))) {
                Intent show = new Intent(Intent.ACTION_MAIN);
                show.setComponent(
                    new ComponentName(pinned.packageName, "com.ziran.app.ZxActivity"));
                show.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK
                    | Intent.FLAG_ACTIVITY_REORDER_TO_FRONT);
                activity.startActivity(show);
            }
            return result;
        } finally {
            client.release();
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
