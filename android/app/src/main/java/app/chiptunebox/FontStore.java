package app.chiptunebox;

import android.content.Context;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;

/** Copies the SoundFont out of the app package on first use and hands it to the engine. */
final class FontStore {
    static final String NAME = "GeneralUser-GS.sf2";
    private static boolean missing;

    /** Blocking. Safe to call from any thread, any number of times. */
    static synchronized boolean ensure(Context ctx) {
        if (Native.nFontReady()) return true;
        if (missing) return false;
        File dir = ctx.getFilesDir();
        File font = new File(dir, NAME);
        try {
            if (!font.exists() || font.length() < 1000000) {
                File tmp = new File(dir, NAME + ".tmp");
                try (InputStream in = ctx.getAssets().open(NAME); OutputStream out = new FileOutputStream(tmp)) {
                    byte[] buf = new byte[1 << 16];
                    int n;
                    while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
                }
                if (!tmp.renameTo(font)) throw new IOException("could not move the sound bank into place");
            }
        } catch (IOException e) {
            missing = true;          // the build had no sound bank in it: only the chip styles will work
            return false;
        }
        return Native.nLoadFont(font.getAbsolutePath());
    }

    static boolean isMissing() { return missing; }

    private FontStore() {}
}
