package app.chiptunebox;

import android.content.Context;
import android.content.SharedPreferences;
import android.content.pm.PackageInfo;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;

/** Copies the sound banks out of the app package (again after every app update) and hands them to the engine. */
final class FontStore {
    static final String NAME = "GeneralUser-GS.sf2";
    static final String PREMIUM = "StudioBank.sf2";
    private static boolean missing;

    /** Blocking. Safe to call from any thread, any number of times. */
    static synchronized boolean ensure(Context ctx) {
        boolean base = Native.nFontReady();
        if (!base && !missing) {
            try {
                base = Native.nLoadFont(copyOut(ctx, NAME).getAbsolutePath());
            } catch (IOException e) {
                missing = true;          // the build had no sound bank in it: only the chip styles will work
            }
        }
        if (base && !Native.nPremiumReady()) {
            try {   // optional: sampled piano and basses. Without it the songs fall back to the base bank.
                Native.nLoadPremium(copyOut(ctx, PREMIUM).getAbsolutePath());
            } catch (IOException | RuntimeException e) { /* fine */ }
        }
        return base;
    }

    private static File copyOut(Context ctx, String name) throws IOException {
        File dir = ctx.getFilesDir();
        File font = new File(dir, name);
        SharedPreferences sp = ctx.getSharedPreferences("banks", Context.MODE_PRIVATE);
        long stamp = 0;
        try {
            PackageInfo pi = ctx.getPackageManager().getPackageInfo(ctx.getPackageName(), 0);
            stamp = pi.lastUpdateTime;
        } catch (Exception ignored) { }
        boolean fresh = font.exists() && font.length() > 1000000 && sp.getLong("stamp_" + name, -1) == stamp;
        if (!fresh) {
            File tmp = new File(dir, name + ".tmp");
            try (InputStream in = ctx.getAssets().open(name); OutputStream out = new FileOutputStream(tmp)) {
                byte[] buf = new byte[1 << 16];
                int n;
                while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
            }
            if (font.exists() && !font.delete()) throw new IOException("could not replace the old sound bank");
            if (!tmp.renameTo(font)) throw new IOException("could not move the sound bank into place");
            sp.edit().putLong("stamp_" + name, stamp).apply();
        }
        return font;
    }

    static boolean isMissing() { return missing; }

    private FontStore() {}
}
