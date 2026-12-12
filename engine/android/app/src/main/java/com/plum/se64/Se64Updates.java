package com.plum.se64;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.net.Uri;
import android.widget.Button;
import android.widget.Toast;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.URL;
import javax.net.ssl.HttpsURLConnection;
import org.json.JSONObject;

final class Se64Updates {
    private static final String REPO = "zwaetschge/skyrim-se64-android";

    private static String latest() throws Exception {
        HttpsURLConnection connection = (HttpsURLConnection) new URL(
                "https://api.github.com/repos/" + REPO + "/releases/latest").openConnection();
        connection.setInstanceFollowRedirects(false);
        connection.setConnectTimeout(8000);
        connection.setReadTimeout(8000);
        connection.setUseCaches(false);
        connection.setRequestProperty("User-Agent", "SE64-Launcher");
        try {
            if (connection.getResponseCode() != 200) throw new IOException();
            try (InputStream in = connection.getInputStream()) {
                ByteArrayOutputStream data = new ByteArrayOutputStream();
                byte[] buffer = new byte[4096];
                for (int n; (n = in.read(buffer)) != -1;) {
                    if (data.size() + n > 262144) throw new IOException();
                    data.write(buffer, 0, n);
                }
                JSONObject release = new JSONObject(data.toString("UTF-8"));
                if (release.getBoolean("draft") || release.getBoolean("prerelease")) throw new IOException();
                return release.getString("tag_name");
            }
        } finally {
            connection.disconnect();
        }
    }

    static void check(Activity activity, Button button) {
        if (!button.isEnabled()) return;
        button.setEnabled(false);
        button.setText(R.string.update_busy);
        new Thread(() -> {
            boolean trusted = Se64Signer.OFFICIAL.equals(Se64Signer.installed(activity));
            String message;
            try {
                String installed = activity.getPackageManager()
                        .getPackageInfo(activity.getPackageName(), 0).versionName;
                String tag = latest();
                int order = Se64ReleaseVersion.compare(tag, installed);
                message = activity.getString(order > 0 ? R.string.update_new : R.string.update_current,
                        installed, tag);
            } catch (Exception unavailable) {
                message = activity.getString(R.string.update_failed);
            }
            String result = (trusted ? "" : activity.getString(R.string.update_signer) + "\n\n")
                    + message + "\n\n" + activity.getString(R.string.update_backup);
            activity.runOnUiThread(() -> {
                if (activity.isFinishing() || activity.isDestroyed()) return;
                button.setEnabled(true);
                button.setText(R.string.update_check);
                new AlertDialog.Builder(activity).setTitle(R.string.update_check).setMessage(result)
                        .setNegativeButton(android.R.string.cancel, null)
                        .setPositiveButton(R.string.update_page, (dialog, which) -> {
                            try {
                                activity.startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(
                                        "https://github.com/" + REPO + "/releases")));
                            } catch (ActivityNotFoundException missing) {
                                Toast.makeText(activity, R.string.update_browser, Toast.LENGTH_LONG).show();
                            }
                        }).show();
            });
        }, "se64-update").start();
    }
}
