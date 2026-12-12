package com.plum.se64;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;

/** Latest game session only. The launcher reads this file from the app's private files directory. */
final class Se64MemoryLog {
    static final int LIMIT = 32768;
    static File file(File filesDir) {
        return new File(filesDir, "se64-memory-events.txt");
    }

    static void record(File filesDir, boolean start, long eventMs, long delayMs, String event,
                       boolean active, long available, long threshold, int low, int thermal)
            throws IOException {
        File log = file(filesDir);
        String row = "unix_ms=" + eventMs + " event=" + event + " active=" + active
                + " sample_delay_ms=" + delayMs + " system_available_bytes=" + available
                + " system_threshold_bytes=" + threshold + " system_low=" + low
                + " thermal_status=" + thermal + "\n";
        byte[] data = row.getBytes(StandardCharsets.US_ASCII);
        if (data.length > LIMIT) return;
        boolean append = !start && log.length() <= LIMIT - data.length;
        try (FileOutputStream out = new FileOutputStream(log, append)) {
            out.write(data);
        }
    }
}
