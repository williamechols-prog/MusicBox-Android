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
    static native void nSetVolume(int inst, int v);
    static native void nSetStage(int inst, int width, int space, int tone);
    static native void nRender(int inst, short[] buf, int frames);
    /** style, seed, key (0..11), bpm, auto (0/1), layers, volume, changing (0/1) */
    static native int[] nInfo(int inst);
    static native String nStyleName(int i);
    static native int nStyleCount();
    /** Loads the SoundFont for the Studio styles (once). */
    static native boolean nLoadFont(String path);
    static native boolean nFontReady();
    /** A Standard MIDI File of a Studio song, or null for a chip style. */
    static native byte[] nMidi(int style, int seed);
    /** Length in seconds of a whole Studio song (0 for chip styles). */
    static native int nSongSeconds(int style, int seed);

    /** Styles below this number are the chip synth; the rest are the sampled-instrument Studio styles. */
    static final int CHIP_STYLES = 15;

    private Native() {}

    /** Pushes the saved Sound stage settings (width %, space %, tone as 0..12 around 6) into an engine copy. */
    static void applyStage(android.content.SharedPreferences p, int inst) {
        nSetStage(inst, p.getInt("st_w", 100), p.getInt("st_s", 100), p.getInt("st_t", 6) - 6);
    }
}
