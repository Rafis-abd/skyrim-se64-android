package com.plum.se64;
import java.io.*;
import java.nio.file.*;
import java.util.*;

/** Run in a disposable working directory with the native aim_channel test binary.
 * Argument is a read-only deployed profile. Only the temporary directory gets written. */
public class AimChannelCheck {
    private static void checkContracts(Path mods) throws Exception {
        String[] events = {"UIListMenu_LoadMenu", "UIListMenu_SelectItemText",
                "UIListMenu_SelectItem", "UIListMenu_CloseMenu", "LM_AddTreeEntries"};
        Set<String> names = new HashSet<>();
        try (DataInputStream in = new DataInputStream(Files.newInputStream(
                mods.resolve("Scripts/AddItemMenuSEListScript.pex")))) {
            if (in.readInt() != 0xfa57c0de) throw new AssertionError("PEX magic");
            in.readInt();
            in.readLong();
            for (int i = 0; i < 3; ++i) in.readUTF();
            int count = in.readUnsignedShort();
            for (int i = 0; i < count; ++i) names.add(in.readUTF());
        }
        if (!names.containsAll(Arrays.asList("CustomMenu", "listmenu", "InvokeStringA",
                "OnLoadMenu", "OnUnloadMenu", "OnSelectText", "OnSelect", "_root.listMenu.")))
            throw new AssertionError("unexpected AIM interface");
        String path = "interface/listmenu.swf";
        byte[] data = Se64HavokPackfile.extractFromBsa(mods.resolve("UIExtensions.bsa").toFile(),
                Collections.singleton(path)).get(path);
        InputStream body = new ByteArrayInputStream(data, 8, data.length - 8);
        if (data[0] == 'C') body = new java.util.zip.InflaterInputStream(body);
        try (InputStream stream = body) {
            String swf = new String(stream.readAllBytes(), java.nio.charset.StandardCharsets.ISO_8859_1);
            for (String event : events)
                if (!names.contains(event) || !swf.contains(event + "\0")) throw new AssertionError(event);
        }
        System.out.println("AIM PEX / UIExtensions SWF event names PASS");
    }

    public static void main(String[] args) throws Exception {
        Path source = Paths.get(args[0]).toAbsolutePath();
        checkContracts(source.resolve("Mods"));
        Files.createSymbolicLink(Paths.get("Mods"), source.resolve("Mods"));
        Files.copy(source.resolve("se64.plugins"), Paths.get("se64.plugins"));
        Se64AimChannel channel = Objects.requireNonNull(Se64AimChannel.connect(new File(".")));
        Process child = new ProcessBuilder("./aim_channel").inheritIO().start();
        int last = 0, round = 0, previous = 0;
        while (child.isAlive()) {
            int req = channel.request();
            if (req != 0 && req != last && round < 2) {
                if (Se64AimChannel.loading(req)) channel.ready(req);
                else {
                    String[] rows = channel.rows(req);
                    for (String row : rows) {
                        if (!Files.isRegularFile(Paths.get("Mods", row))) throw new AssertionError(row);
                    }
                    System.out.println(Arrays.toString(rows));
                    channel.select(req, rows.length);
                    if (round++ == 0) {
                        previous = req;
                        for (int i = 0; i < 90; i++) {
                            channel.pulse(req);
                            Thread.sleep(80);
                        }
                        channel.select(req, 1);
                        channel.pulse(req);
                    } else {
                        channel.select(previous, 0);
                        Thread.sleep(75);
                        if (channel.request() != req) throw new AssertionError("stale reply");
                        channel.cancel(req);
                        channel.pulse(req);
                    }
                }
                last = req;
            }
            Thread.sleep(5);
        }
        if (child.waitFor() != 0 || round != 2 || channel.request() != 0) throw new AssertionError();
        System.out.println("AIM cross-process PASS");
    }
}
