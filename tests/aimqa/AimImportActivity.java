package com.plum.se64;

import android.app.Activity;
import android.os.Bundle;
import android.view.WindowManager;
import android.widget.TextView;
import java.io.*;
import java.util.Locale;
import java.util.concurrent.atomic.AtomicBoolean;

/** Included only by the local QA build. No URI, external path or payload accepted via Intent. */
public final class AimImportActivity extends Activity {
    private static final AtomicBoolean busy = new AtomicBoolean();
    private volatile boolean stopped;
    private TextView status;

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        if (!"com.plum.se64.aimqa".equals(getPackageName()) || !busy.compareAndSet(false,true)) {
            finish();
            return;
        }
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        status = new TextView(this);
        status.setGravity(android.view.Gravity.CENTER);
        status.setTextSize(21);
        status.setText(R.string.aim_check);
        setContentView(status);
        new Thread(this::prepare, "AIM-import").start();
    }

    @Override protected void onStop() {
        stopped = true;
        super.onStop();
    }

    private void prepare() {
        File inbox = new File(getFilesDir(), "aim-in");
        File request = new File(inbox, "request");
        try {
            File obb = getObbDir();
            if (obb == null || !obb.getCanonicalFile().getName().equals(getPackageName()))
                throw new IOException("QA storage");
            File profile = Se64PlayerProfile.prepare(getFilesDir(), "aim26");
            for (String edition : new String[]{"Skyrim Special Edition", "Skyrim Special Edition GOG"}) {
                File saves = new File(profile, "Documents/My Games/" + edition + "/Saves");
                String[] items = saves.list();
                if (items == null || items.length != 0) throw new IOException("profile in use");
            }
            AimImport.build(obb, new File(inbox, "index"), AimPin.SHA, new AimImport.Source() {
                public File get(int part, int count) throws Exception {
                    if (stopped) throw new InterruptedException();
                    String name = String.format(Locale.ROOT, "%04d.bin", part);
                    File file = new File(inbox, name);
                    AimImport.put(request, name);
                    runOnUiThread(() -> status.setText(getString(R.string.aim_part,part+1,count)));
                    long deadline = android.os.SystemClock.elapsedRealtime() + 120000;
                    while (!file.isFile()) {
                        if (stopped || android.os.SystemClock.elapsedRealtime() > deadline)
                            throw new InterruptedException();
                        Thread.sleep(100);
                    }
                    return file;
                }
                public void consumed(File file) throws IOException {
                    if (!file.delete()) throw new IOException("part cleanup");
                }
            });
            AimImport.put(request, "done");
            runOnUiThread(() -> status.setText(R.string.aim_done));
        } catch (Exception ex) {
            android.util.Log.e("AIM-QA", "Import interrupted", ex);
            try { AimImport.put(request, "stopped"); } catch (IOException ignored) {}
            runOnUiThread(() -> status.setText(R.string.aim_failed));
        } finally {
            busy.set(false);
        }
    }
}
