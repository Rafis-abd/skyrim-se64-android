package com.plum.se64;

public class ReleaseVersionTest {
    public static void main(String[] args) {
        assert Se64ReleaseVersion.compare("v0.2.10-lazy", "0.2.9-se64") > 0;
        assert Se64ReleaseVersion.compare("v0.2.6-lazy", "0.2.6-se64") == 0;
        assert Se64ReleaseVersion.compare("v0.2.6-lazy", "0.3.0-lazy") < 0;
        for (String tag : new String[]{null, "v0.2.7-aot", "v0.2.7-lazy/other", "v1.0.0-rc1"}) {
            try {
                Se64ReleaseVersion.compare(tag, "0.2.6-se64");
                throw new AssertionError(tag);
            } catch (IllegalArgumentException expected) { }
        }
    }
}
