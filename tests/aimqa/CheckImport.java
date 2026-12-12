package com.plum.se64;

import java.io.*;
import java.nio.file.*;

class CheckImport {
    public static void main(String[] args) throws Exception {
        File parts = new File(args[0]), root = new File(args[1]), index = new File(parts, "index");
        if (!root.mkdir()) throw new IOException("fresh directory required");
        File existing = new File(root, "run");
        if (!existing.mkdir()) throw new IOException();
        AimImport.put(new File(existing,"untouched"),"old");
        String pin = Se64GameBuilder.sha256File(index);
        try { AimImport.capacity(AimImport.RESERVE + 9, 10); throw new AssertionError(); }
        catch (IOException expected) { System.out.println("Low space refused"); }
        AimImport.Source reader = new AimImport.Source() {
            boolean fault = true;
            public File get(int part, int count) {
                if (part == 1 && fault) { fault = false; return new File(parts, "0000.bin"); }
                return new File(parts, String.format("%04d.bin", part));
            }
            public void consumed(File part) {}
        };
        try { AimImport.build(root,index,pin,reader); throw new AssertionError(); }
        catch (IOException expected) {
            if (!"part 1".equals(expected.getMessage()) || !new File(existing,"untouched").exists()) throw expected;
            System.out.println("Wrong part refused, previous setup preserved");
        }
        AimImport.build(root,index,pin,reader);
        if (!new File(root,"aim-before/untouched").isFile()) throw new AssertionError();
        try { AimImport.build(root,index,pin,reader); throw new AssertionError(); }
        catch (IOException expected) { if (!"already prepared".equals(expected.getMessage())) throw expected; }
        System.out.println("Resume, builder, runtime, plugins, repeat protection PASS");
    }
}
