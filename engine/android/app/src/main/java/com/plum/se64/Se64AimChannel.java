package com.plum.se64;

import java.io.*;
import java.nio.*;
import java.nio.channels.FileChannel;
import java.nio.charset.StandardCharsets;
import java.util.*;

/** UIExtensions listmenu only. The presenter owns reply, the driver owns request + rows. */
final class Se64AimChannel {
    private static final int SIZE = 8 + 512 * 260, MASK = 1023;
    private final MappedByteBuffer page;

    static Se64AimChannel connect(File run) throws IOException {
        File mods = new File(run, "Mods");
        File archive = new File(mods, "UIExtensions.bsa");
        if (!new File(mods, "AddItemMenuSE.esp").isFile() || !archive.isFile()) return null;
        Set<String> paths = new HashSet<>(Arrays.asList("scripts/uimenubase.pex", "interface/listmenu.swf"));
        Map<String, byte[]> files = Se64HavokPackfile.extractFromBsa(archive, paths);
        if (!files.keySet().containsAll(paths)) return null;
        return new Se64AimChannel(new File(run, "aim-list.shm"));
    }

    private Se64AimChannel(File file) throws IOException {
        try (RandomAccessFile f = new RandomAccessFile(file, "rw")) {
            f.setLength(SIZE);
            page = f.getChannel().map(FileChannel.MapMode.READ_WRITE, 0, SIZE);
            page.order(ByteOrder.LITTLE_ENDIAN);
            page.putInt(4, 0);
            page.putInt(0, 0);
        }
    }

    int request() { return page.getInt(0); }
    static boolean loading(int request) { return (request & MASK) == 0; }

    String[] rows(int request) throws IOException {
        int count = request & MASK;
        if (count == 513) return new String[0];
        if (count > 512) throw new IOException();
        String[] result = new String[count];
        byte[] buf = new byte[260];
        for (int i = 0; i < count; i++) {
            page.position(8 + i * buf.length);
            page.get(buf);
            int n = 0;
            while (n < buf.length && buf[n] != 0) n++;
            if (n == 0 || n == buf.length) throw new IOException();
            result[i] = new String(buf, 0, n, StandardCharsets.UTF_8);
        }
        return result;
    }

    private void send(int request, int code) {
        if (request != 0 && request == request()) page.putInt(4, (request & ~MASK) | code);
    }
    // A pulse must never overwrite a pending selection or cancellation.
    void pulse(int request) {
        if (loading(request)) return;
        int reply = page.getInt(4);
        if ((reply & ~MASK) != (request & ~MASK) || (reply & MASK) < 514) return;
        send(request, (reply & MASK) == MASK ? 515 : (reply & MASK) + 1);
    }
    void ready(int request) { if (loading(request)) send(request, 514); }
    void cancel(int request) { send(request, 513); }
    void select(int request, int index) {
        int count = request & MASK;
        if (count <= 512 && index >= 0 && index < count) send(request, index + 1);
    }
}
