package com.plum.se64;

/** Keep the bottom line of a full-height game layer above reported IME occlusion. */
final class Se64ImeOffset {
    static int pixels(boolean editing, int height, int ime, int navigation) {
        if (!editing || height <= 1) return 0;
        // Floating keyboards can leave only the navigation strip. Insets overlap.
        return Math.min(height - 1, Math.max(0, Math.max(ime, navigation)));
    }
}
