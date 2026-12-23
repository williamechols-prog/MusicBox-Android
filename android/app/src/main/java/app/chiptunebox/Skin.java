package app.chiptunebox;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapShader;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.RadialGradient;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.graphics.drawable.Drawable;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.LayerDrawable;
import android.graphics.drawable.StateListDrawable;
import android.view.View;

import java.util.HashMap;
import java.util.Map;

/** Everything that makes Sonorine look like a device: carbon fibre, brushed metal, brass, wood, and the four display looks. */
final class Skin {
    static final int BRASS_HI = 0xFFF3DC8E, BRASS_MID = 0xFFCFA447, BRASS_LO = 0xFF9C7424, BRASS_EDGE = 0xFF4A3510;
    static final int WOOD_HI = 0xFF6A4529, WOOD_LO = 0xFF3F2615, WOOD_EDGE = 0xFF1D0F07;
    static final int STEEL_HI = 0xFF8C9096, STEEL_LO = 0xFF4A4D52, STEEL_EDGE = 0xFF1A1B1D;
    static final int INK = 0xFF2A1A05, CREAM = 0xFFF3DC8E, LED = 0xFFFF3B2A;

    enum Kind { BRASS, WOOD, STEEL }

    // ------------------------------------------------------------------ fonts
    private static final Map<String, Typeface> FONTS = new HashMap<>();

    /** A bundled font, optionally a weight of a variable font. Falls back to a system font if it can't be loaded. */
    static synchronized Typeface font(Context c, String file, int weight, Typeface fallback) {
        String key = file + ":" + weight;
        Typeface t = FONTS.get(key);
        if (t != null) return t;
        try {
            Typeface.Builder b = new Typeface.Builder(c.getAssets(), "fonts/" + file);
            if (weight > 0) b.setFontVariationSettings("'wght' " + weight);
            t = b.build();
        } catch (RuntimeException e) { t = null; }
        if (t == null) {
            try { t = Typeface.createFromAsset(c.getAssets(), "fonts/" + file); } catch (RuntimeException e) { t = null; }
        }
        if (t == null) t = fallback;
        FONTS.put(key, t);
        return t;
    }

    // ------------------------------------------------------------------ keys
    private static GradientDrawable grad(int top, int bot, float r) {
        GradientDrawable g = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM, new int[] {top, bot});
        g.setCornerRadius(r);
        return g;
    }

    private static Drawable keyFace(Kind k, float r, int depth, boolean down, boolean lit) {
        int hi, lo, edge;
        if (lit || k == Kind.BRASS) { hi = BRASS_HI; lo = BRASS_LO; edge = BRASS_EDGE; }
        else if (k == Kind.WOOD) { hi = WOOD_HI; lo = WOOD_LO; edge = WOOD_EDGE; }
        else { hi = STEEL_HI; lo = STEEL_LO; edge = STEEL_EDGE; }
        GradientDrawable base = new GradientDrawable();
        base.setColor(edge);
        base.setCornerRadius(r);
        GradientDrawable face = grad(down ? shade(hi, 0.92f) : hi, down ? shade(lo, 0.92f) : lo, r);
        face.setStroke(Math.max(1, depth / 3), edge);
        if (lit || k == Kind.BRASS) {   // a soft highlight band across the top of a brass key
            GradientDrawable shine = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM, new int[] {0x66FFFFFF, 0x00FFFFFF});
            shine.setCornerRadius(r);
            LayerDrawable ld = new LayerDrawable(new Drawable[] {base, face, shine});
            if (down) { ld.setLayerInset(1, 0, depth, 0, 0); ld.setLayerInset(2, 0, depth, 0, 0); }
            else { ld.setLayerInset(0, 0, depth, 0, 0); ld.setLayerInset(1, 0, 0, 0, depth); ld.setLayerInset(2, 0, 0, 0, depth + (int) (r * 0.9f)); }
            return ld;
        }
        LayerDrawable ld = new LayerDrawable(new Drawable[] {base, face});
        if (down) ld.setLayerInset(1, 0, depth, 0, 0);
        else { ld.setLayerInset(0, 0, depth, 0, 0); ld.setLayerInset(1, 0, 0, 0, depth); }
        return ld;
    }

    private static int shade(int c, float f) {
        return Color.argb(Color.alpha(c), Math.min(255, (int) (Color.red(c) * f)), Math.min(255, (int) (Color.green(c) * f)), Math.min(255, (int) (Color.blue(c) * f)));
    }

    /** A raised key that sinks when it is pressed. */
    static Drawable key(Kind k, boolean lit, float radius, int depth) {
        StateListDrawable s = new StateListDrawable();
        s.addState(new int[] {android.R.attr.state_pressed}, keyFace(k, radius, depth, true, lit));
        s.addState(new int[] {}, keyFace(k, radius, depth, false, lit));
        return s;
    }

    static int keyText(Kind k, boolean lit) { return (lit || k == Kind.BRASS) ? INK : (k == Kind.WOOD ? CREAM : 0xFFEDEDED); }

    /** The round brass edge around the display. */
    static Drawable bezel(float r) {
        GradientDrawable g = new GradientDrawable(GradientDrawable.Orientation.TL_BR, new int[] {BRASS_HI, BRASS_MID, BRASS_LO});
        g.setCornerRadius(r);
        g.setStroke(2, BRASS_EDGE);
        return g;
    }

    /** The brushed-steel outside of the device. */
    static Drawable metal(float r) {
        GradientDrawable g = new GradientDrawable(GradientDrawable.Orientation.LEFT_RIGHT,
                new int[] {0xFF5E6166, 0xFFC9CCD0, 0xFF8E9298, 0xFFD6D9DC, 0xFF666A70});
        g.setCornerRadius(r);
        g.setStroke(2, 0xFF0A0A0B);
        return g;
    }

    /** The recessed tools panel. */
    static Drawable well(float r) {
        GradientDrawable g = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM, new int[] {0xFF050506, 0xFF111113});
        g.setCornerRadius(r);
        g.setStroke(3, BRASS_LO);
        return g;
    }

    // ------------------------------------------------------------------ display looks
    static final class Look {
        final String name, font; final int weight;
        final int ink, dim, glassTop, glassBot, edge; final boolean crt, lcdLight;
        Look(String name, String font, int weight, int ink, int dim, int top, int bot, int edge, boolean crt, boolean light) {
            this.name = name; this.font = font; this.weight = weight; this.ink = ink; this.dim = dim;
            this.glassTop = top; this.glassBot = bot; this.edge = edge; this.crt = crt; this.lcdLight = light;
        }
    }

    static final Look[] LOOKS = {
        new Look("RED LED", "doto.ttf", 800, 0xFFFF3B2A, 0xFF3A0D0A, 0xFF1A0504, 0xFF2B0A08, 0xFF000000, false, false),
        new Look("AMBER CRT", "vt323.ttf", 0, 0xFFFFB000, 0xFF3A2800, 0xFF171000, 0xFF241800, 0xFF000000, true, false),
        new Look("GREEN LCD", "sharetech.ttf", 0, 0xFF7DFFA0, 0xFF12301C, 0xFF04140A, 0xFF082414, 0xFF000000, false, false),
        new Look("GREY LCD", "orbitron.ttf", 700, 0xFF12140F, 0xFFA3A79F, 0xFFC3C6C1, 0xFFAEB2AC, 0xFF5A5D58, false, true),
    };

    static Drawable glass(Look l, float r) {
        GradientDrawable g = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM, new int[] {l.glassTop, l.glassBot});
        g.setCornerRadius(l.crt ? r * 1.6f : r);
        g.setStroke(3, l.edge);
        return g;
    }

    // ------------------------------------------------------------------ carbon fibre
    private static Bitmap weave;

    private static synchronized Bitmap weave() {
        if (weave != null) return weave;
        final int n = 12;   // a 12 x 12 pixel tile of a 2x2 twill, repeated
        int[] px = new int[n * n];
        for (int y = 0; y < n; y++) {
            for (int x = 0; x < n; x++) {
                int cx = x / 3, cy = y / 3;
                boolean horiz = ((cx + cy) & 1) == 0;
                int along = horiz ? x % 3 : y % 3;            // 0..2 across a thread
                int across = horiz ? y % 3 : x % 3;
                int v = 22 + (along == 1 ? 12 : 0) + (across == 1 ? 6 : 0) - (across == 2 ? 6 : 0) - (along == 0 ? 3 : 0);
                if (!horiz) v += 3;
                px[y * n + x] = Color.rgb(v, v, v + 2);
            }
        }
        weave = Bitmap.createBitmap(px, n, n, Bitmap.Config.ARGB_8888);
        return weave;
    }

    /** The carbon-fibre panel: weave, a soft light from the top and darker corners. */
    static final class CarbonView extends View {
        private final Paint weaveP = new Paint(), vig = new Paint();
        private final RectF rect = new RectF();
        private float radius;

        CarbonView(Context c, float radius) {
            super(c);
            this.radius = radius;
            weaveP.setShader(new BitmapShader(weave(), Shader.TileMode.REPEAT, Shader.TileMode.REPEAT));
        }

        @Override protected void onDraw(Canvas cv) {
            rect.set(0, 0, getWidth(), getHeight());
            cv.drawRoundRect(rect, radius, radius, weaveP);
            vig.setShader(new RadialGradient(getWidth() / 2f, getHeight() * 0.28f, Math.max(getWidth(), getHeight()) * 0.85f,
                    new int[] {0x00000000, 0x00000000, 0xAA000000}, new float[] {0f, 0.45f, 1f}, Shader.TileMode.CLAMP));
            cv.drawRoundRect(rect, radius, radius, vig);
        }
    }

    /** Four screws and a speaker slot, drawn on top of the device. */
    static final class Hardware extends View {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final RectF r = new RectF();
        Hardware(Context c) { super(c); setClickable(false); }

        @Override protected void onDraw(Canvas cv) {
            float w = getWidth(), h = getHeight(), d = getResources().getDisplayMetrics().density;
            float sr = 4.2f * d, m = 12f * d;
            float[][] pts = {{m, m}, {w - m, m}, {m, h - m}, {w - m, h - m}};
            for (int i = 0; i < pts.length; i++) {
                p.setShader(new RadialGradient(pts[i][0] - sr * 0.3f, pts[i][1] - sr * 0.3f, sr * 1.4f, 0xFFEDEFF1, 0xFF4B4E52, Shader.TileMode.CLAMP));
                cv.drawCircle(pts[i][0], pts[i][1], sr, p);
                p.setShader(null);
                p.setColor(0xFF1B1C1E);
                p.setStrokeWidth(1.4f * d);
                cv.save();
                cv.rotate(35f + i * 40f, pts[i][0], pts[i][1]);
                cv.drawLine(pts[i][0] - sr * 0.7f, pts[i][1], pts[i][0] + sr * 0.7f, pts[i][1], p);
                cv.restore();
            }
            p.setShader(null);
            float sw = 54f * d, sh = 5f * d;
            r.set(w / 2f - sw / 2f, 7f * d, w / 2f + sw / 2f, 7f * d + sh);
            p.setColor(0xFF050506);
            cv.drawRoundRect(r, sh / 2f, sh / 2f, p);
            p.setColor(0x33FFFFFF);
            r.offset(0, 1f * d);
            r.bottom = r.top + 1f * d;
            cv.drawRect(r, p);
        }
    }

    /** The row of lit segments that shows how far into the song it is. */
    static final class LedBar extends View {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final RectF r = new RectF();
        private float frac;
        private int on = LED, off = 0xFF3A0D0A;
        private boolean glow = true;
        private static final int SEGS = 28;

        LedBar(Context c) { super(c); }

        void set(float f, int onColor, int offColor, boolean glowOn) {
            if (f != frac || onColor != on || offColor != off) { frac = f; on = onColor; off = offColor; glow = glowOn; invalidate(); }
        }

        @Override protected void onDraw(Canvas cv) {
            float w = getWidth(), h = getHeight(), gap = Math.max(2f, w / SEGS * 0.22f), sw = (w - gap * (SEGS - 1)) / SEGS;
            int lit = Math.round(frac * SEGS);
            for (int i = 0; i < SEGS; i++) {
                float x = i * (sw + gap);
                r.set(x, 0, x + sw, h);
                boolean isOn = i < lit;
                p.setColor(isOn ? on : off);
                if (isOn && glow) p.setShadowLayer(h * 0.9f, 0, 0, on); else p.clearShadowLayer();
                cv.drawRoundRect(r, sw * 0.25f, sw * 0.25f, p);
            }
            p.clearShadowLayer();
        }
    }

    private Skin() {}
}
