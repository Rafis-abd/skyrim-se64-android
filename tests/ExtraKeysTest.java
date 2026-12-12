package com.plum.se64;

import java.io.File;
import java.nio.file.Files;
import com.plum.se64.Se64ConfigStore.ExtraButtonAction;

public class ExtraKeysTest {
    public static void main(String[] args) throws Exception {
        String[] ids = "off f5 f9 q t z lalt lshift f c 1 2 3 4 f1 f2 f3 f4".split(" ");
        int[] codes = {0,135,139,45,48,54,57,59,34,31,8,9,10,11,131,132,133,134};
        File dir = Files.createTempDirectory("extra-keys").toFile();
        for (int i = 0; i < ids.length; i++) {
            ExtraButtonAction a = ExtraButtonAction.fromId(ids[i]);
            assert a.id.equals(ids[i]) && a.ordinal() == i && a.androidKeyCode == codes[i];
            Se64ConfigStore.UiConfig cfg = new Se64ConfigStore.UiConfig();
            cfg.extraButtonC = a;
            cfg.extraButtonZ = ExtraButtonAction.fromId(ids[(i + 1) % ids.length]);
            Se64ConfigStore.writeUiConfig(dir, cfg);
            Se64ConfigStore.UiConfig loaded = Se64ConfigStore.readUiConfig(dir);
            assert loaded.extraButtonC == a && loaded.extraButtonZ == cfg.extraButtonZ;
        }
        System.out.println("18 C/Z mappings PASS");
    }
}
