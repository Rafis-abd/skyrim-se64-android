package com.plum.se64;

import java.io.*;
import java.nio.file.*;
import java.util.*;

/** Private QA source set only. No network listener, SAF permission or game payload. */
final class AimImport {
    static final int PART = 64 << 20;
    static final long RESERVE = 5L << 30;
    interface Source {
        File get(int part, int count) throws Exception;
        void consumed(File part) throws IOException;
    }

    private static void check(boolean ok, String reason) throws IOException {
        if (!ok) throw new IOException(reason);
    }

    static void capacity(long free, long remaining) throws IOException {
        check(remaining >= 0 && free >= RESERVE && remaining <= free - RESERVE, "capacity");
    }

    static void put(File file, String value) throws IOException {
        File temp = new File(file + ".tmp");
        Files.write(temp.toPath(), value.getBytes("UTF-8"));
        check(temp.renameTo(file), "checkpoint");
    }

    static void build(File root, File index, String pin, Source source) throws Exception {
        check(index.length() < 1048576 && Se64GameBuilder.sha256File(index).equals(pin), "index");
        File run = new File(root, "run"), work = new File(root, "aim-staging");
        File previous = new File(root, "aim-before");
        check(!previous.exists() || !run.exists(), "already prepared");
        check(!new File(run,"Game").exists() && !new File(run,"Mods").exists()
                && !new File(run,"Saves").exists(), "not fresh");
        check(work.isDirectory() || work.mkdir(), "staging");
        File checkpoint = new File(work, "next");
        int next = checkpoint.exists() ? Integer.parseInt(new String(Files.readAllBytes(checkpoint.toPath()), "UTF-8")) : 0;
        List<String[]> entries = new ArrayList<>();
        List<String> parts = new ArrayList<>();
        long bytes = 0;
        for (String line : Files.readAllLines(index.toPath())) {
            if (line.startsWith("@")) { parts.add(line.substring(1)); continue; }
            String[] fields = line.split("\t", 3);
            check(fields.length == 3 && fields[2].matches("(source|run)/.+") &&
                    !fields[2].contains("..") && !fields[2].contains("\\"), "path");
            entries.add(fields);
            bytes = Math.addExact(bytes, Long.parseLong(fields[1]));
        }
        check(next >= 0 && next <= parts.size() && parts.size() == (bytes + PART - 1) / PART, "size");
        long offset = Math.min(bytes, (long)next * PART);
        capacity(root.getUsableSpace(), bytes - offset);
        byte[] buffer = new byte[1 << 20];
        for (int i = next; i < parts.size(); i++) {
            capacity(root.getUsableSpace(), bytes - offset);
            File input = source.get(i, parts.size());
            long limit = Math.min(bytes, offset + PART);
            check(input.length() == limit - offset && Se64GameBuilder.sha256File(input).equals(parts.get(i)), "part " + i);
            try (InputStream in = new FileInputStream(input)) {
                long start = 0;
                for (String[] fields : entries) {
                    long end = start + Long.parseLong(fields[1]);
                    if (offset < end && limit > start) {
                        File file = new File(work, fields[2]);
                        check(file.getCanonicalPath().startsWith(work.getCanonicalPath() + "/"), "outside");
                        File parent = file.getParentFile();
                        check(parent.isDirectory() || parent.mkdirs(), "mkdir");
                        try (RandomAccessFile dest = new RandomAccessFile(file, "rw")) {
                            check(dest.length() >= offset - start, "gap");
                            dest.seek(offset - start);
                            while (offset < Math.min(limit, end)) {
                                int n = in.read(buffer, 0, (int)Math.min(buffer.length, Math.min(limit, end) - offset));
                                if (n < 0) throw new EOFException();
                                dest.write(buffer, 0, n);
                                offset += n;
                            }
                            if (offset == end) dest.setLength(end - start);
                        }
                    }
                    start = end;
                }
            }
            check(offset == limit, "short part");
            put(checkpoint, Integer.toString(i + 1));
            source.consumed(input);
        }
        for (String[] fields : entries) {
            File file = new File(work, fields[2]);
            check(file.length() == Long.parseLong(fields[1]) &&
                    Se64GameBuilder.sha256File(file).equals(fields[0]), "file checksum");
        }
        File staged = new File(work, "run");
        Se64GameBuilder.buildFromLocalFolders(new File(work, "source"), null, staged, false, null);
        Se64GameBuilder.RuntimeStatus s = Se64GameBuilder.inspectRuntime(staged);
        check(s.isLaunchReady() && s.skyrimCccValid && s.coreEsmCount == 5 && s.freeCcCount == 5, "runtime");
        check(Files.readAllLines(new File(staged,"se64.plugins").toPath()).equals(Arrays.asList(
                "# Managed by SE64 Launcher", "*SkyUI_SE.esp", "*UIExtensions.esp", "*AddItemMenuSE.esp")), "plugins");
        check(!run.exists() || run.renameTo(previous), "archive empty QA setup");
        if (!staged.renameTo(run)) {
            if (previous.exists()) check(previous.renameTo(run), "restore");
            throw new IOException("activate");
        }
    }
}
