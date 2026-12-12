package com.plum.se64;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.zip.ZipInputStream;

public final class LogHeaderTest {
    public static void main(String[] args) throws Exception {
        File dir = Files.createTempDirectory("se64-log").toFile();
        try {
            for (boolean lazy : new boolean[]{true, false}) {
                String header = Se64LogExporter.apkLine("test", lazy, args[0]);
                ByteArrayOutputStream out = new ByteArrayOutputStream();
                Se64LogExporter.writeGitHubLogZip(out, header, dir, dir);
                try (ZipInputStream zip = new ZipInputStream(new ByteArrayInputStream(out.toByteArray()))) {
                    if (!zip.getNextEntry().getName().equals("diagnostics-and-driver-log.txt"))
                        throw new AssertionError();
                    String line = new BufferedReader(new InputStreamReader(zip, StandardCharsets.UTF_8)).readLine();
                    String expected = "APK: test | Engine: " + (lazy ? "Lazy JIT" : "Expert AOT")
                            + " | cert SHA-256: " + args[0];
                    if (!line.equals(expected)) throw new AssertionError(line);
                    System.out.println(line);
                }
            }
        } finally {
            Files.delete(dir.toPath());
        }
    }
}
