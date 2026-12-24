package app.chiptunebox;

/** The music engine (C++). Copy 0 plays live, copy 1 renders files, and they never touch each other. */
final class Native {
    static { System.loadLibrary("chiptune"); }

    private static boolean ready;

    static synchronized void ensure() {
        if (!ready) { nInit(0); nInit(1); ready = true; }
    }

    static native void nInit(int inst);
    static native void nStart(int inst, int style, int seed, boolean autoOn);
    static native void nRequest(int inst, int style, int seed);
    static native void nSetAuto(int inst, boolean on);
    /** A preset's genres (style numbers, up to 6): the next song comes from them in order or at random. null clears it. */
    static native void nSetPool(int inst, int[] styles, boolean random);
    static native boolean nLoadPremium(String path);
    static native boolean nPremiumReady();
    static native void nSetVolume(int inst, int v);
    static native void nSetStage(int inst, int width, int space, int tone);
    static native void nRender(int inst, short[] buf, int frames);
    /** style (+32 for Retro), seed, key (0..11), bpm, auto (0/1), layers, elapsed s, changing (0/1), length s, minor (0/1) */
    static native int[] nInfo(int inst);
    static native String nStyleName(int i);
    static native int nStyleCount();
    /** Loads the SoundFont for the Studio styles (once). */
    static native boolean nLoadFont(String path);
    static native boolean nFontReady();
    /** A Standard MIDI File of a song. */
    static native byte[] nMidi(int style, int seed);
    /** Length in seconds of a whole song. */
    static native int nSongSeconds(int style, int seed);

    /** A style number is the Studio style id (0..24) plus RETRO (32) when Retro Synth should play it. */
    static final int RETRO = 32;
    static final int STUDIO_COUNT = 20;
    /** The Studio styles in the order they appear on the keys. Arcade lives only in Retro Synth. Jazz Quartet, Brass, Hymn and Gospel (21..24) are new in 4.6; Chamber Strings, Celtic, Waltz and Random left the Studio grid. */
    static final int[] STUDIO_IDS = {0, 21, 22, 3, 1, 5, 6, 7, 8, 23, 24, 11, 12, 20, 14, 15, 16, 17, 18, 2};
    /** The styles that have a Retro Synth voicing, in the order they appear on the keys. */
    static final int[] RETRO_IDS = {13, 14, 15, 12, 16, 17, 18, 19};

    static boolean isRetro(int style) { return (style & RETRO) != 0; }

    static boolean studioHas(int id) { for (int s : STUDIO_IDS) if (s == id) return true; return false; }

    /** True when a style number names something the engine can play in that mode. */
    static boolean valid(int style) { int id = style & 31; return isRetro(style) ? retroHas(id) : studioHas(id); }

    static boolean retroHas(int id) { for (int r : RETRO_IDS) if (r == id) return true; return false; }

    /** The same song idea in the other mode (Retro falls back to Arcade if that style has no Retro voicing). */
    static int switchMode(int style, boolean toRetro) {
        int id = style & 31;
        if (toRetro) return (retroHas(id) ? id : RETRO_IDS[0]) | RETRO;
        return studioHas(id) ? id : 8;     // Retro Arcade has no Studio twin: Synthwave is the closest
    }

    static int randomSeed(java.util.Random rnd) { return (rnd.nextInt() & 0x7FFFFFFF) | 1; }

    /** Old builds stored style numbers with a different meaning; forget them once. */
    static void migrate(android.content.SharedPreferences p) {
        if (p.getInt("layout", 0) < 4) p.edit().remove("style").putInt("layout", 4).remove("saved").apply();
    }

    private Native() {}

    /** Pushes the saved Sound stage settings (width %, space %, tone as 0..12 around 6) into an engine copy. */
    static void applyStage(android.content.SharedPreferences p, int inst) {
        nSetStage(inst, p.getInt("st_w", 100), p.getInt("st_s", 100), p.getInt("st_t", 6) - 6);
    }
}
