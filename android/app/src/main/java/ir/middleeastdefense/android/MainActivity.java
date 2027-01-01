package ir.middleeastdefense.android;

import android.content.Context;
import android.content.SharedPreferences;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.view.View;

import org.json.JSONObject;
import org.libsdl.app.SDLActivity;

import java.io.BufferedReader;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;

import javax.net.ssl.HttpsURLConnection;

public final class MainActivity extends SDLActivity {
    private static volatile Context appContext;
    private static final String PREFS_NAME = "md2_private_session";
    private static final String SESSION_KEY = "session_json";

    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL2", "middleeastdefense2" };
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        appContext = getApplicationContext();
        try {
            copyPackagedAssets();
        } catch (Exception error) {
            throw new IllegalStateException("Unable to prepare game assets", error);
        }
        super.onCreate(savedInstanceState);
        enterImmersiveMode();
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) enterImmersiveMode();
    }

    private void enterImmersiveMode() {
        final View decor = getWindow().getDecorView();
        decor.setSystemUiVisibility(
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                | View.SYSTEM_UI_FLAG_FULLSCREEN
        );
    }

    private void copyPackagedAssets() throws Exception {
        final String manifestName = "asset_manifest.sha256";
        final File destination = new File(getFilesDir(), "MiddleEastDefense2");
        if (!destination.exists() && !destination.mkdirs()) throw new IllegalStateException("Cannot create private game directory");
        final File marker = new File(destination, ".asset_manifest.sha256");
        final String packagedManifest;
        try (InputStream input = getAssets().open(manifestName)) {
            packagedManifest = readUtf8(input);
        }
        if (marker.isFile()) {
            try (FileInputStream input = new FileInputStream(marker)) {
                if (packagedManifest.equals(readUtf8(input))) {
                    boolean complete = true;
                    for (String entry : packagedManifest.split("\\n")) {
                        String trimmed = entry.trim();
                        if (trimmed.length() >= 67 && !new File(destination, trimmed.substring(66)).isFile()) { complete = false; break; }
                    }
                    if (complete) return;
                }
            }
        }

        for (String line : packagedManifest.split("\n")) {
            if (line.trim().isEmpty()) continue;
            if (line.length() < 67 || line.charAt(64) != ' ' || line.charAt(65) != ' ') throw new IllegalStateException("Bad asset manifest entry");
            line = line.trim();
            if (line.isEmpty()) continue;
            final String expectedHash = line.substring(0, 64);
            final String relative = line.substring(66).replace('\\', '/');
            if (relative.startsWith("/") || relative.contains("../") || relative.equals("..")) throw new IllegalStateException("Unsafe asset path");
            final File output = new File(destination, relative);
            File parent = output.getParentFile();
            if (parent != null && !parent.exists() && !parent.mkdirs()) throw new IllegalStateException("Cannot create asset directory");
            final MessageDigest digest = MessageDigest.getInstance("SHA-256");
            try (InputStream input = getAssets().open(relative); FileOutputStream stream = new FileOutputStream(output)) {
                byte[] buffer = new byte[32768];
                int count;
                while ((count = input.read(buffer)) != -1) {
                    digest.update(buffer, 0, count);
                    stream.write(buffer, 0, count);
                }
                stream.getFD().sync();
            }
            StringBuilder actualHash = new StringBuilder();
            for (byte value : digest.digest()) actualHash.append(String.format(java.util.Locale.ROOT, "%02x", value & 0xff));
            if (!expectedHash.equals(actualHash.toString())) throw new IllegalStateException("Asset checksum mismatch: " + relative);
        }
        try (FileOutputStream stream = new FileOutputStream(marker)) {
            stream.write(packagedManifest.getBytes(StandardCharsets.UTF_8));
            stream.getFD().sync();
        }
    }

    private static String readUtf8(InputStream input) throws Exception {
        ByteArrayOutputStream output = new ByteArrayOutputStream();
        byte[] buffer = new byte[4096];
        int count;
        while ((count = input.read(buffer)) != -1) output.write(buffer, 0, count);
        return output.toString("UTF-8");
    }

    public static String httpRequest(String method, String url, String jsonBody, String bearerToken) {
        HttpURLConnection connection = null;
        int status = -1;
        String responseBody = "";
        try {
            URL parsedUrl = new URL(url);
            if (!"https".equalsIgnoreCase(parsedUrl.getProtocol())) {
                throw new IllegalArgumentException("HTTPS is required");
            }
            connection = (HttpsURLConnection) parsedUrl.openConnection();
            connection.setRequestMethod(method);
            connection.setConnectTimeout(10000);
            connection.setReadTimeout(10000);
            connection.setUseCaches(false);
            connection.setInstanceFollowRedirects(false);
            connection.setRequestProperty("Accept", "application/json");
            if (bearerToken != null && !bearerToken.isEmpty()) {
                connection.setRequestProperty("Authorization", "Bearer " + bearerToken);
            }
            if ("POST".equals(method)) {
                connection.setDoOutput(true);
                connection.setRequestProperty("Content-Type", "application/json; charset=utf-8");
                byte[] bytes = (jsonBody == null ? "{}" : jsonBody).getBytes(StandardCharsets.UTF_8);
                try (OutputStream output = connection.getOutputStream()) { output.write(bytes); }
            } else if (!"GET".equals(method)) {
                throw new IllegalArgumentException("Only GET and POST are supported");
            }
            status = connection.getResponseCode();
            InputStream stream = status >= 400 ? connection.getErrorStream() : connection.getInputStream();
            if (stream != null) {
                StringBuilder body = new StringBuilder();
                try (BufferedReader reader = new BufferedReader(new InputStreamReader(stream, StandardCharsets.UTF_8))) {
                    String line;
                    while ((line = reader.readLine()) != null) body.append(line);
                }
                responseBody = body.toString();
            }
        } catch (Exception error) {
            responseBody = error.getMessage() == null ? error.getClass().getSimpleName() : error.getMessage();
        } finally {
            if (connection != null) connection.disconnect();
        }
        try {
            JSONObject result = new JSONObject();
            result.put("status", status);
            result.put("body", responseBody);
            return result.toString();
        } catch (Exception impossible) {
            return "{\"status\":-1,\"body\":\"response serialization failed\"}";
        }
    }

    public static boolean saveSessionJson(String json) {
        Context context = appContext;
        if (context == null || json == null) return false;
        try {
            JSONObject parsed = new JSONObject(json);
            JSONObject account = parsed.optJSONObject("account");
            if (parsed.optString("username").isEmpty() || parsed.optString("token").isEmpty() || account == null || account.optString("username").isEmpty()) return false;
            return preferences(context).edit().putString(SESSION_KEY, json).commit();
        } catch (Exception error) { return false; }
    }

    public static String loadSessionJson() {
        Context context = appContext;
        if (context == null) return "";
        String value = preferences(context).getString(SESSION_KEY, "");
        try {
            JSONObject parsed = new JSONObject(value);
            JSONObject account = parsed.optJSONObject("account");
            return !parsed.optString("username").isEmpty() && !parsed.optString("token").isEmpty()
                && account != null && !account.optString("username").isEmpty() ? value : "";
        } catch (Exception error) { return ""; }
    }

    public static boolean clearSessionJson() {
        Context context = appContext;
        return context != null && preferences(context).edit().remove(SESSION_KEY).commit();
    }

    public static boolean openRegistrationUrl() {
        final MainActivity activity = (MainActivity) SDLActivity.getContext();
        if (activity == null) return false;
        activity.runOnUiThread(() -> {
            Intent intent = new Intent(Intent.ACTION_VIEW, Uri.parse("https://middleeastdefense.ir"));
            intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            activity.startActivity(intent);
        });
        return true;
    }

    private static SharedPreferences preferences(Context context) {
        return context.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE);
    }
}
