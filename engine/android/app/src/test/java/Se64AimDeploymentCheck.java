package com.plum.se64;

import com.plum.se64.Se64VortexCatalog.*;

public final class Se64AimDeploymentCheck {
    private static final String CORE = "se64-skse-core";
    private static final String SCRIPT = "scripts/additemmenuse.pex";

    private static void add(VortexState state, String id, String path) {
        ManagedMod mod = new ManagedMod();
        mod.id = id;
        for (String rel : new String[]{path, "Scripts/Shared.pex"}) {
            StagedFile file = new StagedFile();
            file.relPath = rel;
            mod.files.add(file);
        }
        state.modsById.put(id, mod);
        state.activeProfile().enabledModIds.add(id);
    }

    private static void check(VortexState state, String aim, String shared) {
        DeploymentPlan plan = Se64VortexCatalog.computeDeploymentPlan(state);
        if (!aim.equals(plan.fileWinnerModId.get(SCRIPT))
                || !shared.equals(plan.fileWinnerModId.get("scripts/shared.pex"))) {
            throw new AssertionError(plan.fileWinnerModId);
        }
    }

    public static void main(String[] args) {
        VortexState state = new VortexState();
        add(state, "aim", "Scripts/AddItemMenuSE.pex");
        add(state, CORE, SCRIPT);
        check(state, "aim", CORE);
        java.util.Collections.reverse(state.activeProfile().enabledModIds);
        check(state, "aim", "aim");
        add(state, "patch", "Scripts/AddItemMenuSE.pex");
        check(state, "patch", "patch");
        state.activeProfile().enabledModIds.remove("aim");
        state.activeProfile().enabledModIds.remove("patch");
        check(state, CORE, CORE);
        System.out.println("AIM deployment PASS");
    }
}
