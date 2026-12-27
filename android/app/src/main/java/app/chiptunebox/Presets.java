package app.chiptunebox;

import android.content.SharedPreferences;

/** The four preset keys: each holds up to six genres (style numbers, +32 for Retro Synth) and plays them in order or at random. */
final class Presets {
    static final int COUNT = 4, MAX = 6;

    private static final int[][] DEFAULTS = {
        {1, 2, 3, 21, 16, 14},                // mellow: Piano Classical, Piano Nocturne, Piano Ballad, Jazz Piano, Classical, Ambient
        {11, 12, 7, 0, 21, 8},                // upbeat: Funk, Jazz Vibes, Piano Easy, Jazz, Jazz Piano, Synthwave
        {8, 15, 18, 22 , 13 | 32, 18 | 32},   // electronic: Synthwave, Night Drive, BPM, BPM Trance, then Arcade and BPM in Retro Synth
        {14, 17, 5, 6, 23, 3},                // calm: Ambient, Deep Drone, Cinematic, Piano Cinema, Hymn, Piano Ballad
    };
    private static final boolean[] DEFAULT_RANDOM = {false, true, true, false};

    static int active(SharedPreferences p) { int a = p.getInt("preset", -1); return a >= 0 && a < COUNT ? a : -1; }

    static void setActive(SharedPreferences p, int idx) { p.edit().putInt("preset", idx).apply(); }

    static boolean random(SharedPreferences p, int idx) { return p.getBoolean("pre" + idx + "_rand", DEFAULT_RANDOM[idx]); }

    static int[] list(SharedPreferences p, int idx) {
        String s = p.getString("pre" + idx + "_list", null);
        if (s == null) return DEFAULTS[idx].clone();
        int[] tmp = new int[MAX]; int n = 0;
        for (String part : s.split(",")) {
            if (part.isEmpty() || n >= MAX) continue;
            try {
                int v = Integer.parseInt(part.trim());
                if (Native.valid(v)) tmp[n++] = v;
            } catch (NumberFormatException ignored) { }
        }
        if (n == 0) return DEFAULTS[idx].clone();
        return java.util.Arrays.copyOf(tmp, n);
    }

    static void save(SharedPreferences p, int idx, int[] list, boolean random) {
        StringBuilder sb = new StringBuilder();
        for (int v : list) { if (sb.length() > 0) sb.append(','); sb.append(v); }
        p.edit().putString("pre" + idx + "_list", sb.toString()).putBoolean("pre" + idx + "_rand", random).apply();
    }

    private Presets() {}
}
