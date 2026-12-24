package app.chiptunebox;

import java.util.Locale;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * A song is its recipe: a style, a mode (Studio or Retro Synth) and a 31-bit seed. 40 bits (3 version, 5 style, 1 mode, 31 seed) become
 * eight characters, shown as XXXX-XXXX. The same code always makes the same song.
 */
final class SongCode {
    static final int VERSION = 2;
    private static final String ALPHA = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
    private static final String[] KEYS = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    private static final Pattern DASHED = Pattern.compile("([A-Za-z0-9]{4})-([A-Za-z0-9]{4})");

    static String keyName(int k) { return KEYS[((k % 12) + 12) % 12]; }

    static String encode(int style, int seed) {
        long v = ((long) VERSION << 37) | ((long) (style & 31) << 32) | ((long) (Native.isRetro(style) ? 1 : 0) << 31) | (seed & 0x7FFFFFFFL);
        char[] c = new char[8];
        for (int i = 7; i >= 0; i--) { c[i] = ALPHA.charAt((int) (v & 31)); v >>>= 5; }
        return new String(c, 0, 4) + "-" + new String(c, 4, 4);
    }

    /** Finds a code in pasted text or a link. Returns {style, seed}, or null if there is none. */
    static int[] decode(String text, int styleCount) {
        if (text == null) return null;
        String t = text.trim();
        String raw = null;
        int link = t.indexOf("song/");
        if (link >= 0) t = t.substring(link + 5);
        Matcher m = DASHED.matcher(t);
        if (m.find()) raw = m.group(1) + m.group(2);
        else {
            String flat = t.replace("-", "").replace(" ", "");
            if (flat.length() == 8) raw = flat;
        }
        if (raw == null) return null;
        long v = 0;
        for (char ch : raw.toUpperCase(Locale.ROOT).toCharArray()) {
            if (ch == 'O') ch = '0'; else if (ch == 'I' || ch == 'L') ch = '1';
            int d = ALPHA.indexOf(ch);
            if (d < 0) return null;
            v = (v << 5) | d;
        }
        int ver = (int) ((v >>> 37) & 7);
        int style = (int) ((v >>> 32) & 31);
        int seed = (int) (v & 0x7FFFFFFFL);
        boolean retro = ((v >>> 31) & 1) != 0;
        if (ver != VERSION || style >= styleCount) return null;
        if (retro && !Native.retroHas(style)) return null;
        if (!retro && !Native.studioHas(style)) return null;
        return new int[] {style | (retro ? Native.RETRO : 0), seed};
    }

    private SongCode() {}
}
