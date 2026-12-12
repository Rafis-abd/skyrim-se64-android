package com.plum.se64;

final class Se64ReleaseVersion {
    // Ignore legacy and non-Lazy channels. Compare numeric components, never tag text.
    static int compare(String tag, String installed) {
        if (tag == null || !tag.matches("v[0-9]{1,9}(\\.[0-9]{1,9}){2}-lazy")
                || installed == null || !installed.matches("[0-9]{1,9}(\\.[0-9]{1,9}){2}-(lazy|se64)"))
            throw new IllegalArgumentException();
        String[] remote = tag.substring(1, tag.indexOf('-')).split("\\.");
        String[] local = installed.substring(0, installed.indexOf('-')).split("\\.");
        for (int i = 0; i < 3; i++) {
            int order = Integer.compare(Integer.parseInt(remote[i]), Integer.parseInt(local[i]));
            if (order != 0) return order;
        }
        return 0;
    }
}
