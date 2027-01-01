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
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;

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
