package com.plum.se64;

import java.io.*;
import java.nio.file.Files;
import java.util.zip.*;

public final class MemoryLogTest {
    static String export(File run, File files) throws IOException {
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        Se64LogExporter.writeGitHubLogZip(out, "test", run, files);
        try (ZipInputStream zip = new ZipInputStream(new ByteArrayInputStream(out.toByteArray()))) {
            String memory = "";
            boolean summary = false;
            for (ZipEntry e; (e = zip.getNextEntry()) != null;) {
                if (e.getName().equals("memory-events.txt")) memory = new String(zip.readAllBytes());
                if (e.getName().equals("diagnostics-and-driver-log.txt")) summary = true;
            }
            assert summary;
            return memory;
        }
    }

    public static void main(String[] args) throws IOException {
        File run = Files.createTempDirectory("run").toFile();
        File files = Files.createTempDirectory("files").toFile();
        assert !Se64LogExporter.hasExportableLogs(run, files);
        assert export(run, files).isEmpty();
        for (String event : new String[]{"start", "trim_10", "trim_15", "low"})
            Se64MemoryLog.record(files, event.equals("start"), 123, 3, event, true, 4096, 512, 0, -1);
        assert Se64LogExporter.hasExportableLogs(run, files);
        String log = export(run, files);
        assert log.contains("trim_10") && log.contains("trim_15") && log.contains("event=low");
        assert log.contains("system_available_bytes=4096") && log.contains("thermal_status=-1");
        Se64MemoryLog.record(files, true, 222, 1, "start", false, -1, -1, -1, -1);
        assert !export(run, files).contains("trim_");
        for (int i = 0; i < 500; i++)
            Se64MemoryLog.record(files, false, i, 0, "trim_15", true, 1024, 2048, 1, 3);
        assert Se64MemoryLog.file(files).length() <= Se64MemoryLog.LIMIT;
        assert export(run, files).contains("unix_ms=499 ");
        System.out.println("Bounded session log, reset, missing metrics and ZIP export PASS");
    }
}
