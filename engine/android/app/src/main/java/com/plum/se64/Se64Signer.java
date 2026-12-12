package com.plum.se64;

import android.content.Context;
import android.content.pm.PackageManager;
import android.content.pm.Signature;
import java.security.MessageDigest;

final class Se64Signer {
    static final String OFFICIAL = "65a05d989cb07769f0c202f6629ec3bb1fdff9311eb507917531417e8fd19a70";

    static String installed(Context context) {
        try {
            Signature[] signers = context.getPackageManager().getPackageInfo(
                    context.getPackageName(), PackageManager.GET_SIGNING_CERTIFICATES)
                    .signingInfo.getApkContentsSigners();
            if (signers.length != 1) return "";
            byte[] hash = MessageDigest.getInstance("SHA-256").digest(signers[0].toByteArray());
            StringBuilder hex = new StringBuilder(64);
            for (byte b : hash) hex.append(Integer.toHexString(256 + (b & 255)).substring(1));
            return hex.toString();
        } catch (Exception unavailable) {
            return "";
        }
    }
}
