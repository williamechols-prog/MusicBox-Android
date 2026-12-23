package app.chiptunebox;

import android.content.SharedPreferences;

/** The four preset keys: each holds up to six genres (style numbers, +32 for Retro Synth) and plays them in order or at random. */
final class Presets {
    static final int COUNT = 4, MAX = 6;

    private static final int[][] DEFAULTS = {
        {0, 2, 3, 4, 16, 14},                 // mellow: Jazz Trio, Lo-Fi, Piano Ballad, Chamber Strings, Classical, Ambient
        {11, 12, 7, 6, 1, 9},                 // upbeat: Funk, Pop, Reggae, Folk, Blues Shuffle, Celtic
        {8, 15, 18, 13, 15 | 32, 18 | 32},    // electronic: Synthwave, Night Drive, BPM, Arcade, and two Retro Synth
        {14, 17, 5, 16, 10, 4},               // calm: Ambient, Deep Drone, Cinematic, Classical, Waltz, Chamber Strings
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
                if ((v & 31) < Native.STUDIO_COUNT && (!Native.isRetro(v) || Native.retroHas(v & 31))) tmp[n++] = v;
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
