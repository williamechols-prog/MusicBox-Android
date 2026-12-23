package app.chiptunebox;

import android.Manifest;
import android.app.Activity;
import android.app.AlertDialog;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.ContentResolver;
import android.content.ContentValues;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.os.Handler;
import android.os.Looper;
import android.provider.MediaStore;
import android.text.SpannableString;
import android.text.Spanned;
import android.text.style.ForegroundColorSpan;
import android.util.DisplayMetrics;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.Window;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.SeekBar;
import android.widget.TextView;
import android.widget.Toast;

import java.io.IOException;
import java.io.OutputStream;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

public class MainActivity extends Activity {
    private static final int TEXT = 0xFFE6EDF3, MUTED = 0xFF8B949E;
    private static final int DIALOG = android.R.style.Theme_Material_Dialog_Alert;
    private static final int RATE = 44100;

    private SharedPreferences prefs;
    private final Handler handler = new Handler(Looper.getMainLooper());
    private float scale = 1f;

    // display
    private LinearLayout glassBox;
    private TextView tvMode, tvStyle, tvKey, tvCode, tvElapsed, tvTotal;
    private Skin.LedBar led;
    private TextView[] lookKeys;
    private int look;
    // controls
    private TextView btnPlay, segStudio, segRetro;
    private final TextView[] presetKeys = new TextView[Presets.COUNT];
    private TextView[] styleKeys = new TextView[32];
    private LinearLayout gridBox;
    private boolean gridRetro;
    private volatile boolean exporting;

    // ---------------------------------------------------------------- small UI helpers
    /** Design units are dp on a 390 x 800 screen, scaled down when the phone is smaller. */
    private int px(float v) { return Math.max(1, Math.round(v * getResources().getDisplayMetrics().density * scale)); }
    private int dp(int v) { return Math.round(v * getResources().getDisplayMetrics().density); }

    private TextView label(String text, float sp, int color, boolean bold) {
        TextView t = new TextView(this);
        t.setText(text);
        t.setTextSize(TypedValue.COMPLEX_UNIT_SP, sp * scale);
        t.setTextColor(color);
        t.setIncludeFontPadding(false);
        if (bold) t.setTypeface(Typeface.DEFAULT_BOLD);
        return t;
    }

    private TextView key(String text, Skin.Kind kind, float sp, float radius) {
        TextView t = label(text, sp, Skin.keyText(kind, false), true);
        t.setGravity(Gravity.CENTER);
        t.setSingleLine(true);
        t.setClickable(true);
        t.setLetterSpacing(0.04f);
        setKey(t, kind, false, radius);
        return t;
    }

    private void setKey(TextView t, Skin.Kind kind, boolean lit, float radius) {
        String state = kind.name() + lit + radius + scale;
        if (state.equals(t.getTag())) return;     // nothing changed: keep the drawable
        t.setTag(state);
        t.setBackground(Skin.key(kind, lit, px(radius), px(3.5f)));
        t.setTextColor(Skin.keyText(kind, lit));
        t.setPadding(px(4), px(2), px(4), px(5));
    }

    private LinearLayout.LayoutParams lp(int w, int h, float weight, float l, float t, float r, float b) {
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(w, h, weight);
        p.setMargins(px(l), px(t), px(r), px(b));
        return p;
    }

    private LinearLayout.LayoutParams row(float h, float l, float t, float r, float b) {
        return lp(ViewGroup.LayoutParams.MATCH_PARENT, px(h), 0, l, t, r, b);
    }

    private LinearLayout hbox() {
        LinearLayout r = new LinearLayout(this);
        r.setOrientation(LinearLayout.HORIZONTAL);
        return r;
    }

    private void toast(String s) { Toast.makeText(this, s, Toast.LENGTH_SHORT).show(); }

    // ---------------------------------------------------------------- screen
    @Override
    protected void onCreate(Bundle b) {
        super.onCreate(b);
        Native.ensure();
        final Context appCtx = getApplicationContext();
        new Thread(() -> FontStore.ensure(appCtx), "sound-bank").start();
        prefs = getSharedPreferences(PlayerService.PREFS, MODE_PRIVATE);
        Native.migrate(prefs);
        look = Math.max(0, Math.min(Skin.LOOKS.length - 1, prefs.getInt("look", 0)));

        DisplayMetrics dm = getResources().getDisplayMetrics();
        float wdp = dm.widthPixels / dm.density, hdp = dm.heightPixels / dm.density - 72f;   // leave room for the status and navigation bars
        boolean wide = dm.widthPixels > dm.heightPixels;
        if (wide) hdp = dm.heightPixels / dm.density;                       // full screen in landscape
        scale = wide ? Math.max(0.4f, Math.min(1.6f, Math.min(wdp / 800f, hdp / 420f)))
                     : Math.max(0.6f, Math.min(1.15f, Math.min(wdp / 390f, hdp / 800f)));

        Window w = getWindow();
        w.setStatusBarColor(0xFF050506);
        w.setNavigationBarColor(0xFF050506);

        FrameLayout outer = new FrameLayout(this);
        outer.setBackgroundColor(0xFF050506);

        FrameLayout frame = new FrameLayout(this);
        frame.setBackground(Skin.metal(px(34)));
        frame.setPadding(px(7), px(7), px(7), px(7));
        FrameLayout.LayoutParams fp = new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT);
        fp.setMargins(px(6), px(6), px(6), px(6));
        outer.addView(frame, fp);

        FrameLayout inner = new FrameLayout(this);
        inner.addView(new Skin.CarbonView(this, px(28)), new FrameLayout.LayoutParams(-1, -1));
        frame.addView(inner, new FrameLayout.LayoutParams(-1, -1));

        LinearLayout col = new LinearLayout(this);
        col.setOrientation(LinearLayout.VERTICAL);
        LinearLayout side = col;
        if (wide) {                       // two columns: player on the left, styles and tools on the right
            LinearLayout both = hbox();
            both.setPadding(px(18), px(8), px(18), px(8));
            side = new LinearLayout(this);
            side.setOrientation(LinearLayout.VERTICAL);
            both.addView(col, lp(0, -1, 1, 0, 0, 7, 0));
            both.addView(side, lp(0, -1, 1, 7, 0, 0, 0));
            inner.addView(both, new FrameLayout.LayoutParams(-1, -1));
        } else {
            col.setPadding(px(14), px(20), px(14), px(14));
            inner.addView(col, new FrameLayout.LayoutParams(-1, -1));
        }
        frame.addView(new Skin.Hardware(this), new FrameLayout.LayoutParams(-1, -1));

        buildPlaque(col, wide);
        buildSegments(col);
        buildDisplay(col);
        if (!wide) buildLookRow(col);
        buildTransport(col);
        if (wide) buildLookRow(side);
        buildStyleGrid(side);
        buildTools(side);

        setContentView(outer);
        applyLook();
        handleIntent(getIntent());
    }

    private void buildPlaque(LinearLayout col, boolean wide) {
        TextView plaque = label("SONORINE", 20, Skin.INK, true);
        plaque.setTypeface(Skin.font(this, "cinzel.ttf", 800, Typeface.SERIF));
        plaque.setLetterSpacing(0.22f);
        plaque.setGravity(Gravity.CENTER);
        GradientDrawable pl = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM, new int[] {Skin.BRASS_HI, Skin.BRASS_MID, Skin.BRASS_LO});
        pl.setCornerRadius(px(8));
        pl.setStroke(px(1.5f), Skin.BRASS_EDGE);
        plaque.setBackground(pl);
        TextView home = key("\u2039 HOME", Skin.Kind.STEEL, 12, 8);
        home.setOnClickListener(v -> finish());
        LinearLayout top = hbox();
        top.addView(home, lp(px(78), -1, 0, 0, 0, 8, 0));
        top.addView(plaque, lp(0, -1, 1, 0, 0, 0, 0));
        col.addView(top, wide ? row(34, 0, 0, 0, 6) : row(38, 14, 6, 14, 8));
    }

    private void buildSegments(LinearLayout col) {
        LinearLayout seg = hbox();
        segStudio = key("STUDIO", Skin.Kind.WOOD, 12, 9);
        segRetro = key("RETRO SYNTH", Skin.Kind.WOOD, 12, 9);
        seg.addView(segStudio, lp(0, -1, 1, 0, 0, 4, 0));
        seg.addView(segRetro, lp(0, -1, 1, 4, 0, 0, 0));
        col.addView(seg, row(34, 0, 0, 0, 8));
        segStudio.setOnClickListener(v -> setMode(false));
        segRetro.setOnClickListener(v -> setMode(true));
    }

    private void buildDisplay(LinearLayout col) {
        LinearLayout bezel = new LinearLayout(this);
        bezel.setBackground(Skin.bezel(px(16)));
        bezel.setPadding(px(7), px(7), px(7), px(7));
        glassBox = new LinearLayout(this);
        glassBox.setOrientation(LinearLayout.VERTICAL);
        glassBox.setGravity(Gravity.CENTER_HORIZONTAL);
        glassBox.setPadding(px(12), px(10), px(12), px(10));
        bezel.addView(glassBox, new LinearLayout.LayoutParams(-1, -1));

        tvMode = label("", 11, 0, true);
        tvMode.setLetterSpacing(0.2f);
        tvMode.setGravity(Gravity.CENTER);
        tvStyle = label("", 34, 0, true);
        tvStyle.setGravity(Gravity.CENTER);
        tvStyle.setSingleLine(true);
        tvStyle.setEllipsize(android.text.TextUtils.TruncateAt.END);
        tvKey = label("", 14, 0, false);
        tvKey.setGravity(Gravity.CENTER);
        tvKey.setSingleLine(true);
        tvCode = label("", 15, 0, true);
        tvCode.setGravity(Gravity.CENTER);
        tvCode.setPadding(px(14), px(4), px(14), px(4));
        led = new Skin.LedBar(this);
        tvElapsed = label("0:00", 11, 0, false);
        tvTotal = label("0:00", 11, 0, false);

        glassBox.addView(tvMode, lp(-1, -2, 0, 0, 0, 0, 0));
        glassBox.addView(spacer(), lp(-1, 0, 1, 0, 0, 0, 0));
        glassBox.addView(tvStyle, lp(-1, -2, 0, 0, 0, 0, 0));
        glassBox.addView(tvKey, lp(-1, -2, 0, 0, 6, 0, 0));
        glassBox.addView(spacer(), lp(-1, 0, 1, 0, 0, 0, 0));
        LinearLayout codeRow = hbox();
        codeRow.setGravity(Gravity.CENTER);
        codeRow.addView(tvCode);
        glassBox.addView(codeRow, lp(-1, -2, 0, 0, 0, 0, 8));
        glassBox.addView(led, lp(-1, px(9), 0, 0, 0, 0, 3));
        LinearLayout times = hbox();
        times.addView(tvElapsed, lp(0, -2, 1, 0, 0, 0, 0));
        tvTotal.setGravity(Gravity.END);
        times.addView(tvTotal, lp(0, -2, 1, 0, 0, 0, 0));
        glassBox.addView(times, lp(-1, -2, 0, 0, 0, 0, 0));
        col.addView(bezel, lp(-1, 0, 1.55f, 0, 0, 0, 7));
    }

    private View spacer() { return new View(this); }

    private void buildLookRow(LinearLayout col) {
        LinearLayout r = hbox();
        r.setGravity(Gravity.CENTER);
        lookKeys = new TextView[Skin.LOOKS.length];
        for (int i = 0; i < Skin.LOOKS.length; i++) {
            TextView k = key(Skin.LOOKS[i].name, Skin.Kind.STEEL, 9, 7);
            k.setAutoSizeTextTypeUniformWithConfiguration(5, 9, 1, TypedValue.COMPLEX_UNIT_SP);
            final int idx = i;
            k.setOnClickListener(v -> { look = idx; prefs.edit().putInt("look", idx).apply(); applyLook(); });
            lookKeys[i] = k;
            r.addView(k, lp(0, -1, 1, i == 0 ? 0 : 3, 0, 0, 0));
        }
        col.addView(r, row(26, 22, 0, 22, 8));      // centered, with the same margin on both sides
    }

    private void buildTransport(LinearLayout col) {
        LinearLayout t = hbox();
        TextView prev = key("\u23EE", Skin.Kind.WOOD, 20, 14);
        btnPlay = key("PLAY", Skin.Kind.BRASS, 18, 26);
        TextView next = key("\u23ED", Skin.Kind.WOOD, 20, 14);
        t.addView(prev, lp(0, -1, 1, 0, 0, 7, 0));
        t.addView(btnPlay, lp(0, -1, 1.7f, 0, 0, 7, 0));
        t.addView(next, lp(0, -1, 1, 0, 0, 0, 0));
        col.addView(t, row(54, 0, 0, 0, 8));

        btnPlay.setOnClickListener(v -> { askNotificationPermission(); PlayerService.cmd(this, PlayerService.A_TOGGLE); });
        prev.setOnClickListener(v -> { askNotificationPermission(); PlayerService.cmd(this, PlayerService.A_PREV); });
        next.setOnClickListener(v -> { askNotificationPermission(); PlayerService.cmd(this, PlayerService.A_NEXT); });

        TextView cap = label("PRESETS   \u00b7   HOLD 2 SECONDS TO CHOOSE GENRES", 8.5f, 0xFFB9A774, true);
        cap.setLetterSpacing(0.12f);
        col.addView(cap, lp(-2, -2, 0, 2, 0, 0, 4));
        LinearLayout r = hbox();
        for (int i = 0; i < Presets.COUNT; i++) {
            final int idx = i;
            TextView k = key("PRESET " + (i + 1), Skin.Kind.WOOD, 11, 11);
            holdToEdit(k, idx);
            presetKeys[i] = k;
            r.addView(k, lp(0, -1, 1, i == 0 ? 0 : 3, 0, i == Presets.COUNT - 1 ? 0 : 3, 0));
        }
        col.addView(r, row(36, 0, 0, 0, 10));
    }

    private long holdStart;
    private boolean holdFired;
    private Runnable holdTask;

    /** A tap switches the preset on or off. Holding for two seconds opens its settings. */
    private void holdToEdit(final TextView k, final int idx) {
        k.setOnTouchListener((v, ev) -> {
            switch (ev.getActionMasked()) {
                case android.view.MotionEvent.ACTION_DOWN:
                    holdFired = false;
                    holdTask = () -> { holdFired = true; k.performHapticFeedback(android.view.HapticFeedbackConstants.LONG_PRESS); editPreset(idx); };
                    handler.postDelayed(holdTask, 2000);
                    break;
                case android.view.MotionEvent.ACTION_UP:
                case android.view.MotionEvent.ACTION_CANCEL:
                    if (holdTask != null) handler.removeCallbacks(holdTask);
                    break;
                default:
                    break;
            }
            return false;
        });
        k.setOnClickListener(v -> {
            if (holdFired) { holdFired = false; return; }
            togglePreset(idx);
        });
    }

    private void togglePreset(int idx) {
        askNotificationPermission();
        if (Presets.active(prefs) == idx) { PlayerService.cmdPreset(this, -1); toast("Preset " + (idx + 1) + " off. Staying on this genre"); }
        else PlayerService.cmdPreset(this, idx);
        refresh();
    }

    private void editPreset(final int idx) {
        final String[] names = new String[Native.STUDIO_COUNT + Native.RETRO_IDS.length];
        final int[] ids = new int[names.length];
        for (int i = 0; i < Native.STUDIO_COUNT; i++) { ids[i] = Native.STUDIO_IDS[i]; names[i] = Native.nStyleName(ids[i]); }
        for (int i = 0; i < Native.RETRO_IDS.length; i++) {
            int n = Native.STUDIO_COUNT + i;
            ids[n] = Native.RETRO_IDS[i] | Native.RETRO;
            names[n] = Native.nStyleName(Native.RETRO_IDS[i]) + "  (Retro Synth)";
        }
        int[] have = Presets.list(prefs, idx);
        final boolean[] on = new boolean[names.length];
        int count = 0;
        for (int v : have) for (int i = 0; i < ids.length; i++) if (ids[i] == v) { on[i] = true; count++; }
        final int[] picked = {count};

        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setPadding(dp(16), dp(4), dp(16), 0);
        final android.widget.RadioGroup group = new android.widget.RadioGroup(this);
        group.setOrientation(LinearLayout.HORIZONTAL);
        android.widget.RadioButton rot = new android.widget.RadioButton(this), rnd = new android.widget.RadioButton(this);
        rot.setId(1); rnd.setId(2);
        rot.setText("In order"); rnd.setText("Random");
        rot.setTextColor(TEXT); rnd.setTextColor(TEXT);
        group.addView(rot); group.addView(rnd);
        group.check(Presets.random(prefs, idx) ? 2 : 1);
        box.addView(group, lp(-1, -2, 0, 0, 0, 0, 2));
        final TextView head = label("", 12, MUTED, false);
        box.addView(head, lp(-2, -2, 0, 0, 0, 0, 4));
        final Runnable upd = () -> head.setText("Choose up to " + Presets.MAX + " genres  \u00b7  " + picked[0] + " chosen");
        upd.run();
        final android.widget.ListView list = new android.widget.ListView(this);
        list.setChoiceMode(android.widget.ListView.CHOICE_MODE_MULTIPLE);
        list.setAdapter(new android.widget.ArrayAdapter<String>(this, android.R.layout.simple_list_item_multiple_choice, names));
        for (int i = 0; i < on.length; i++) list.setItemChecked(i, on[i]);
        list.setOnItemClickListener((parent, view, pos, id) -> {
            int n = 0; for (int i = 0; i < names.length; i++) if (list.isItemChecked(i)) n++;
            if (n > Presets.MAX) { list.setItemChecked(pos, false); toast("A preset holds up to " + Presets.MAX + " genres"); n--; }
            picked[0] = n; upd.run();
        });
        box.addView(list, lp(-1, dp(320), 0, 0, 0, 0, 0));
        new AlertDialog.Builder(this, DIALOG).setTitle("Preset " + (idx + 1)).setView(box)
                .setPositiveButton("Save", (d, w) -> {
                    int n = 0; int[] out = new int[Presets.MAX];
                    for (int i = 0; i < ids.length && n < Presets.MAX; i++) if (list.isItemChecked(i)) out[n++] = ids[i];
                    if (n == 0) { toast("Pick at least one genre. Nothing changed"); return; }
                    Presets.save(prefs, idx, java.util.Arrays.copyOf(out, n), group.getCheckedRadioButtonId() == 2);
                    if (Presets.active(prefs) == idx) PlayerService.cmd(this, PlayerService.A_POOL);
                    toast("Preset " + (idx + 1) + " saved. Tap it to play");
                    refresh();
                })
                .setNegativeButton("Cancel", null).show();
    }

    private void buildStyleGrid(LinearLayout col) {
        TextView lab = label("STYLE", 10, 0xFFB9A774, true);
        lab.setLetterSpacing(0.18f);
        col.addView(lab, lp(-2, -2, 0, 2, 0, 0, 4));
        gridBox = new LinearLayout(this);
        gridBox.setOrientation(LinearLayout.VERTICAL);
        col.addView(gridBox, lp(-1, 0, 1.45f, 0, 0, 0, 10));
        gridRetro = isRetroMode();
        fillGrid();
    }

    private void fillGrid() {
        gridBox.removeAllViews();
        int[] ids;
        if (gridRetro) ids = Native.RETRO_IDS;
        else ids = Native.STUDIO_IDS;
        for (int i = 0; i < styleKeys.length; i++) styleKeys[i] = null;
        int rows = (ids.length + 3) / 4;
        for (int rIdx = 0; rIdx < rows; rIdx++) {
            LinearLayout line = hbox();
            for (int c = 0; c < 4; c++) {
                int n = rIdx * 4 + c;
                if (n >= ids.length) break;
                final int id = ids[n];
                TextView k = key(Native.nStyleName(id), Skin.Kind.WOOD, 11, 9);
                k.setSingleLine(false);
                k.setMaxLines(2);
                k.setAutoSizeTextTypeUniformWithConfiguration(6, 12, 1, TypedValue.COMPLEX_UNIT_SP);
                k.setOnClickListener(v -> pickStyle(id | (gridRetro ? Native.RETRO : 0)));
                styleKeys[id] = k;
                line.addView(k, lp(0, -1, 1, c == 0 ? 0 : 2.5f, 0, c == 3 ? 0 : 2.5f, 0));
            }
            gridBox.addView(line, lp(-1, 0, 1, 0, rIdx == 0 ? 0 : 2.5f, 0, rIdx == rows - 1 ? 0 : 2.5f));
        }
    }

    private void buildTools(LinearLayout col) {
        LinearLayout well = new LinearLayout(this);
        well.setOrientation(LinearLayout.VERTICAL);
        well.setBackground(Skin.well(px(14)));
        well.setPadding(px(9), px(7), px(9), px(9));
        TextView lab = label("TOOLS", 9, 0xFFB9A774, true);
        lab.setLetterSpacing(0.22f);
        well.addView(lab, lp(-2, -2, 0, 2, 0, 0, 5));

        LinearLayout r1 = hbox();
        TextView save = key("SAVE", Skin.Kind.STEEL, 11, 8);
        TextView share = key("SHARE", Skin.Kind.STEEL, 11, 8);
        TextView code = key("CODE", Skin.Kind.STEEL, 11, 8);
        TextView mine = key("SONGS", Skin.Kind.STEEL, 11, 8);
        addEven(r1, save, share, code, mine);
        well.addView(r1, row(30, 0, 0, 0, 5));
        LinearLayout r2 = hbox();
        TextView wav = key("WAV", Skin.Kind.STEEL, 11, 8);
        TextView midi = key("MIDI", Skin.Kind.STEEL, 11, 8);
        TextView sound = key("SOUND STAGE", Skin.Kind.BRASS, 11, 8);
        r2.addView(wav, lp(0, -1, 1, 0, 0, 5, 0));
        r2.addView(midi, lp(0, -1, 1, 0, 0, 5, 0));
        r2.addView(sound, lp(0, -1, 2.15f, 0, 0, 0, 0));
        well.addView(r2, row(30, 0, 0, 0, 0));
        col.addView(well, lp(-1, -2, 0, 0, 0, 0, 6));

        TextView credit = label("Piano: Salamander Grand Piano V3, Alexander Holm (CC BY 3.0). Basses: Karoryfer (CC0). Sounds: GeneralUser GS.", 7.5f, 0xFF8A8F96, false);
        credit.setGravity(Gravity.CENTER);
        col.addView(credit, lp(-1, -2, 0, 0, 0, 0, 0));

        save.setOnClickListener(v -> saveSong());
        share.setOnClickListener(v -> shareSong());
        code.setOnClickListener(v -> askCode());
        mine.setOnClickListener(v -> showSaved());
        wav.setOnClickListener(v -> askExportLength());
        midi.setOnClickListener(v -> exportMidi());
        sound.setOnClickListener(v -> showSoundStage());
    }

    private void addEven(LinearLayout r, TextView... ks) {
        for (int i = 0; i < ks.length; i++) r.addView(ks[i], lp(0, -1, 1, 0, 0, i == ks.length - 1 ? 0 : 5, 0));
    }

    @Override
    public void onWindowFocusChanged(boolean focus) {
        super.onWindowFocusChanged(focus);
        DisplayMetrics dm = getResources().getDisplayMetrics();
        if (focus && dm.widthPixels > dm.heightPixels) getWindow().getDecorView().setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION);
    }

    @Override
    protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        handleIntent(intent);
    }

    @Override
    protected void onResume() {
        super.onResume();
        handler.removeCallbacks(poll);
        handler.post(poll);
    }

    @Override
    protected void onPause() {
        handler.removeCallbacks(poll);
        super.onPause();
    }

    private final Runnable poll = new Runnable() {
        @Override public void run() {
            refresh();
            handler.postDelayed(this, 250);
        }
    };

    // ---------------------------------------------------------------- display looks
    private void applyLook() {
        Skin.Look l = Skin.LOOKS[look];
        glassBox.setBackground(Skin.glass(l, px(10)));
        Typeface big = Skin.font(this, l.font, l.weight, Typeface.MONOSPACE);
        Typeface small = Skin.font(this, l.font, l.weight > 0 ? Math.min(l.weight, 600) : 0, Typeface.MONOSPACE);
        TextView[] all = {tvMode, tvStyle, tvKey, tvCode, tvElapsed, tvTotal};
        for (TextView t : all) { t.setTextColor(l.ink); t.setTypeface(t == tvStyle ? big : small); }
        float size = l.crt ? 1.28f : (l.font.equals("orbitron.ttf") ? 0.82f : 1f);
        tvStyle.setAutoSizeTextTypeUniformWithConfiguration(Math.round(12 * scale), Math.round(34 * scale * size), 1, TypedValue.COMPLEX_UNIT_SP);
        tvKey.setTextSize(TypedValue.COMPLEX_UNIT_SP, 14 * scale * (l.crt ? 1.25f : 1f));
        tvCode.setTextSize(TypedValue.COMPLEX_UNIT_SP, 15 * scale * (l.crt ? 1.25f : 1f));
        tvMode.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11 * scale * (l.crt ? 1.2f : 1f));
        boolean glow = !l.lcdLight;
        for (TextView t : all) {
            if (glow) t.setShadowLayer(px(l.crt ? 6 : 8), 0, 0, l.ink); else t.setShadowLayer(0, 0, 0, 0);
        }
        GradientDrawable box = new GradientDrawable();
        box.setColor(0x00000000);
        box.setStroke(px(1.2f), l.ink & 0x00FFFFFF | 0x99000000);
        box.setCornerRadius(px(4));
        tvCode.setBackground(box);
        for (int i = 0; i < lookKeys.length; i++) {
            Skin.Kind k = i == look ? Skin.Kind.BRASS : Skin.Kind.STEEL;
            setKey(lookKeys[i], k, false, 7);
        }
        refresh();
    }

    // ---------------------------------------------------------------- style and mode picking
    private int pendingStyle = -1;
    private long pendingUntil = 0;

    private boolean styleAvailable(int style) { return Native.isRetro(style) || Native.nFontReady(); }

    private void showPending(int style) {   // light the key the moment it is touched, before the song change finishes
        pendingStyle = style; pendingUntil = android.os.SystemClock.uptimeMillis() + 6000;
        refresh();
    }

    private void pickStyle(int style) {
        if (!styleAvailable(style)) {
            toast(FontStore.isMissing() ? "This build has no sound bank, so only Retro Synth works"
                                        : "The sound bank is still loading. Try again in a moment");
            return;
        }
        showPending(style);
        askNotificationPermission();
        PlayerService.cmdStyle(this, style);
    }

    private boolean isRetroMode() { return Native.isRetro(currentStyle()); }

    private void setMode(boolean retro) {
        int cur = currentStyle();
        if (Native.isRetro(cur) == retro) return;
        int next = Native.switchMode(cur, retro);
        if (PlayerService.sStarted) pickStyle(next);
        else { prefs.edit().putInt("style", next).apply(); refresh(); }
    }

    // ---------------------------------------------------------------- state
    private int currentStyle() {
        if (PlayerService.sStarted) return Native.nInfo(0)[0];
        int s = prefs.getInt("style", 0);
        if (!Native.valid(s)) s = 0;
        return s;
    }

    private static String clock(int s) { return String.format(Locale.US, "%d:%02d", Math.max(0, s) / 60, Math.max(0, s) % 60); }

    private void refresh() {
        boolean started = PlayerService.sStarted;
        int[] info = Native.nInfo(0);
        int style = started ? info[0] : currentStyle();
        if (pendingStyle >= 0) {
            if ((started && info[0] == pendingStyle) || android.os.SystemClock.uptimeMillis() > pendingUntil) pendingStyle = -1;
            else style = pendingStyle;
        }
        int preset = Presets.active(prefs);
        boolean retro = Native.isRetro(style);
        Skin.Look l = Skin.LOOKS[look];

        if (retro != gridRetro) { gridRetro = retro; fillGrid(); }
        setKey(segStudio, retro ? Skin.Kind.WOOD : Skin.Kind.BRASS, !retro, 9);
        setKey(segRetro, retro ? Skin.Kind.BRASS : Skin.Kind.WOOD, retro, 9);

        String name = Native.nStyleName(style);
        tvMode.setText((retro ? "RETRO SYNTH" : "STUDIO") + (preset >= 0 ? "  \u00b7  PRESET " + (preset + 1) : ""));
        tvStyle.setText(l.crt ? "> " + name.toUpperCase(Locale.US) + "_" : (l.lcdLight || l.font.equals("sharetech.ttf") ? name.toUpperCase(Locale.US) : name));
        String code = started ? SongCode.encode(info[0], info[1]) : "----  ----";
        tvKey.setText(started ? "KEY " + SongCode.keyName(info[2]).toUpperCase(Locale.US) + (info[9] == 1 ? " MINOR" : " MAJOR") + "   \u00b7   " + info[3] + " BPM" : "PRESS PLAY");
        tvCode.setText(l.crt ? "[" + code + "]" : code);
        int total = info[8], elapsed = Math.min(info[6], total);
        led.set(started && total > 0 ? (float) elapsed / total : 0f, l.ink, l.dim, !l.lcdLight);
        tvElapsed.setText(started ? clock(elapsed) : "0:00");
        tvTotal.setText(started ? clock(total) : "0:00");

        btnPlay.setText(PlayerService.sPlaying ? "PAUSE" : "PLAY");
        for (int i = 0; i < presetKeys.length; i++) setKey(presetKeys[i], i == preset ? Skin.Kind.BRASS : Skin.Kind.WOOD, false, 11);
        for (int i = 0; i < styleKeys.length; i++) {
            TextView k = styleKeys[i];
            if (k == null) continue;
            boolean sel = (i | (retro ? Native.RETRO : 0)) == style;
            setKey(k, sel ? Skin.Kind.BRASS : Skin.Kind.WOOD, false, 9);
            if (sel) {
                SpannableString s = new SpannableString("\u25CF " + Native.nStyleName(i));
                s.setSpan(new ForegroundColorSpan(Skin.LED), 0, 1, Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
                k.setText(s);
            } else {
                k.setText(Native.nStyleName(i));
                k.setTextColor(!retro && !Native.nFontReady() ? 0xFF9A8460 : Skin.keyText(Skin.Kind.WOOD, false));
            }
        }
    }

    private void showSoundStage() {
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setPadding(dp(20), dp(8), dp(20), dp(4));
        addStageSlider(box, "Width", "st_w", 200, 100, "Narrow = mono, 100 = normal, high = wide separation");
        addStageSlider(box, "Space", "st_s", 200, 100, "How much room and echo surrounds the music");
        addStageSlider(box, "Tone", "st_t", 12, 6, "Darker to brighter (the middle is neutral)");
        TextView note = label("Width, Space and Tone work in both Studio and Retro Synth.", 12, MUTED, false);
        box.addView(note, lp(-2, -2, 0, 0, 6, 0, 0));
        new AlertDialog.Builder(this, DIALOG).setTitle("Sound stage").setView(box)
                .setPositiveButton("Done", null)
                .setNeutralButton("Reset", (d, w) -> {
                    prefs.edit().putInt("st_w", 100).putInt("st_s", 100).putInt("st_t", 6).apply();
                    Native.applyStage(prefs, 0);
                    toast("Sound stage reset");
                }).show();
    }

    private void addStageSlider(LinearLayout box, String name, final String key, int max, int def, String hint) {
        final TextView head = label("", 14, TEXT, true);
        final int[] shown = {prefs.getInt(key, def)};
        final boolean tone = key.equals("st_t");
        final Runnable upd = () -> head.setText(name + "   " + (tone ? (shown[0] - 6 > 0 ? "+" : "") + (shown[0] - 6) + " dB" : shown[0] + " %"));
        upd.run();
        box.addView(head, lp(-2, -2, 0, 0, 12, 0, 0));
        box.addView(label(hint, 12, MUTED, false), lp(-2, -2, 0, 0, 0, 0, 2));
        SeekBar sb = new SeekBar(this);
        sb.setMax(max); sb.setProgress(shown[0]);
        sb.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override public void onProgressChanged(SeekBar b, int p, boolean fromUser) {
                if (!fromUser) return;
                shown[0] = p; upd.run();
                prefs.edit().putInt(key, p).apply();
                Native.applyStage(prefs, 0);
            }
            @Override public void onStartTrackingTouch(SeekBar b) { }
            @Override public void onStopTrackingTouch(SeekBar b) { }
        });
        box.addView(sb, lp(-1, -2, 0, 0, 0, 0, 0));
    }

    private void askNotificationPermission() {
        if (Build.VERSION.SDK_INT >= 33
                && checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED) {
            requestPermissions(new String[] {Manifest.permission.POST_NOTIFICATIONS}, 1);
        }
    }

    private void handleIntent(Intent intent) {
        if (intent == null || intent.getData() == null) return;
        Uri d = intent.getData();
        if (!"chiptunebox".equals(d.getScheme()) && !"sonorine".equals(d.getScheme())) return;
        int[] r = SongCode.decode(d.toString(), 21);
        if (r == null) { toast("That song code is not valid"); return; }
        PlayerService.cmdRecipe(this, r[0], r[1]);
    }

    // ---------------------------------------------------------------- saving and sharing songs
    private String songName(int style, int key, int bpm) {
        return Native.nStyleName(style) + (Native.isRetro(style) ? " (Retro Synth)" : "") + " in " + SongCode.keyName(key) + ", " + bpm + " bpm";
    }

    private List<String[]> savedList() {
        List<String[]> out = new ArrayList<>();
        String s = prefs.getString("saved", "");
        for (String line : s.split("\n")) {
            int bar = line.indexOf('|');
            if (bar > 0) out.add(new String[] {line.substring(0, bar), line.substring(bar + 1)});
        }
        return out;
    }

    private void writeSaved(List<String[]> list) {
        StringBuilder sb = new StringBuilder();
        for (String[] e : list) sb.append(e[0]).append('|').append(e[1]).append('\n');
        prefs.edit().putString("saved", sb.toString()).apply();
    }

    private void saveSong() {
        if (!PlayerService.sStarted) { toast("Start a song first"); return; }
        int[] info = Native.nInfo(0);
        String code = SongCode.encode(info[0], info[1]);
        List<String[]> list = savedList();
        for (String[] e : list) if (e[0].equals(code)) { toast("Already saved"); return; }
        list.add(0, new String[] {code, songName(info[0], info[2], info[3])});
        writeSaved(list);
        toast("Saved. Find it under My songs");
    }

    private void shareSong() {
        if (!PlayerService.sStarted) { toast("Start a song first"); return; }
        int[] info = Native.nInfo(0);
        String code = SongCode.encode(info[0], info[1]);
        String text = "Sonorine: " + songName(info[0], info[2], info[3]) + "\nSong code: " + code
                + "\nchiptunebox://song/" + code.replace("-", "");
        Intent send = new Intent(Intent.ACTION_SEND).setType("text/plain").putExtra(Intent.EXTRA_TEXT, text);
        startActivity(Intent.createChooser(send, "Share this song"));
    }

    private void showSaved() {
        final List<String[]> list = savedList();
        if (list.isEmpty()) { toast("Nothing saved yet"); return; }
        String[] names = new String[list.size()];
        for (int i = 0; i < names.length; i++) names[i] = list.get(i)[1] + "\n" + list.get(i)[0];
        AlertDialog dlg = new AlertDialog.Builder(this, DIALOG)
                .setTitle("My songs  (hold one to delete it)")
                .setItems(names, (d, which) -> {
                    int[] r = SongCode.decode(list.get(which)[0], 21);
                    if (r != null) { askNotificationPermission(); PlayerService.cmdRecipe(this, r[0], r[1]); }
                })
                .setNegativeButton("Close", null)
                .create();
        dlg.show();
        dlg.getListView().setOnItemLongClickListener((parent, view, pos, id) -> {
            final String[] e = list.get(pos);
            new AlertDialog.Builder(this, DIALOG).setTitle("Delete this song?").setMessage(e[1])
                    .setPositiveButton("Delete", (d2, w) -> {
                        List<String[]> now = savedList();
                        for (int i = 0; i < now.size(); i++) if (now.get(i)[0].equals(e[0])) { now.remove(i); break; }
                        writeSaved(now);
                        dlg.dismiss();
                        toast("Deleted");
                    })
                    .setNegativeButton("Keep", null).show();
            return true;
        });
    }

    private void askCode() {
        final EditText in = new EditText(this);
        in.setHint("XXXX-XXXX");
        in.setSingleLine(true);
        in.setTextColor(TEXT);
        in.setHintTextColor(MUTED);
        in.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        try {
            ClipboardManager cm = (ClipboardManager) getSystemService(Context.CLIPBOARD_SERVICE);
            ClipData cd = cm.getPrimaryClip();
            if (cd != null && cd.getItemCount() > 0 && cd.getItemAt(0).getText() != null) {
                int[] r = SongCode.decode(cd.getItemAt(0).getText().toString(), 21);
                if (r != null) in.setText(SongCode.encode(r[0], r[1]));
            }
        } catch (RuntimeException ignored) { }
        new AlertDialog.Builder(this, DIALOG).setTitle("Play a song from its code")
                .setMessage("Type or paste a code, or a whole shared message.")
                .setView(in)
                .setPositiveButton("Play", (d, w) -> {
                    int[] r = SongCode.decode(in.getText().toString(), 21);
                    if (r == null) toast("That is not a valid song code");
                    else { askNotificationPermission(); PlayerService.cmdRecipe(this, r[0], r[1]); }
                })
                .setNegativeButton("Cancel", null).show();
    }

    // ---------------------------------------------------------------- audio files
    private void askExportLength() {
        if (!PlayerService.sStarted) { toast("Start a song first"); return; }
        if (exporting) { toast("Already making a file"); return; }
        final int[] cur = Native.nInfo(0);
        final String[] names = {"The whole song", "1 minute", "2 minutes", "3 minutes", "5 minutes"};
        final int[] secs = {0, 60, 120, 180, 300};
        new AlertDialog.Builder(this, DIALOG).setTitle("Make a WAV file of this song")
                .setItems(names, (d, which) -> {
                    int len = secs[which];
                    if (len == 0) len = Math.max(30, Native.nSongSeconds(cur[0], cur[1]));
                    exportWav(cur[0], cur[1], len);
                })
                .setNegativeButton("Cancel", null).show();
    }

    private void exportMidi() {
        if (!PlayerService.sStarted) { toast("Start a song first"); return; }
        final int[] info = Native.nInfo(0);
        try {
            byte[] data = Native.nMidi(info[0], info[1]);
            if (data == null) { toast("Could not make the MIDI file"); return; }
            String name = Native.nStyleName(info[0]).replace(' ', '_') + "_" + SongCode.encode(info[0], info[1]) + ".mid";
            ContentValues cv = new ContentValues();
            cv.put(MediaStore.Audio.Media.DISPLAY_NAME, name);
            cv.put(MediaStore.Audio.Media.MIME_TYPE, "audio/midi");
            cv.put(MediaStore.Audio.Media.RELATIVE_PATH, Environment.DIRECTORY_MUSIC + "/Sonorine");
            ContentResolver cr = getContentResolver();
            Uri uri = cr.insert(MediaStore.Audio.Media.EXTERNAL_CONTENT_URI, cv);
            if (uri == null) throw new IOException("the phone would not create the file");
            try (OutputStream os = cr.openOutputStream(uri)) {
                if (os == null) throw new IOException("could not open the file");
                os.write(data);
            }
            new AlertDialog.Builder(this, DIALOG).setTitle("Saved")
                    .setMessage("The MIDI file is in your Music folder, under Sonorine. Open it in any music app to change the instruments or edit the notes.")
                    .setPositiveButton("Share it", (d, w) -> {
                        Intent send = new Intent(Intent.ACTION_SEND).setType("audio/midi")
                                .putExtra(Intent.EXTRA_STREAM, uri).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
                        startActivity(Intent.createChooser(send, "Share the MIDI file"));
                    })
                    .setNegativeButton("Done", null).show();
        } catch (IOException e) {
            toast("Could not make the file: " + e.getMessage());
        }
    }

    private void exportWav(final int style, final int seed, final int secs) {
        exporting = true;
        final AlertDialog dlg = new AlertDialog.Builder(this, DIALOG).setTitle("Making your file")
                .setMessage("Playing the song from its start into a file. This takes a few seconds.")
                .setCancelable(false).show();
        new Thread(() -> {
            Uri made = null;
            String error = null;
            try {
                made = writeWav(style, seed, secs);
            } catch (Exception e) {
                error = String.valueOf(e.getMessage());
            }
            final Uri u = made;
            final String err = error;
            runOnUiThread(() -> {
                exporting = false;
                dlg.dismiss();
                if (u == null) toast("Could not make the file: " + err);
                else offerShare(u);
            });
        }, "chiptune-export").start();
    }

    private Uri writeWav(int style, int seed, int secs) throws IOException {
        Native.ensure();
        Native.nSetVolume(1, 170);
        Native.applyStage(prefs, 1);
        Native.nStart(1, style, seed, false);
        String name = Native.nStyleName(style).replace(' ', '_') + "_" + SongCode.encode(style, seed) + ".wav";
        ContentValues cv = new ContentValues();
        cv.put(MediaStore.Audio.Media.DISPLAY_NAME, name);
        cv.put(MediaStore.Audio.Media.MIME_TYPE, "audio/x-wav");
        cv.put(MediaStore.Audio.Media.RELATIVE_PATH, Environment.DIRECTORY_MUSIC + "/Sonorine");
        cv.put(MediaStore.Audio.Media.IS_PENDING, 1);
        ContentResolver cr = getContentResolver();
        Uri uri = cr.insert(MediaStore.Audio.Media.EXTERNAL_CONTENT_URI, cv);
        if (uri == null) throw new IOException("the phone would not create the file");
        boolean ok = false;
        try (OutputStream os = cr.openOutputStream(uri)) {
            if (os == null) throw new IOException("could not open the file");
            final int total = secs * RATE;
            final int fadeFrames = 3 * RATE;
            ByteBuffer hdr = ByteBuffer.allocate(44).order(ByteOrder.LITTLE_ENDIAN);
            hdr.put("RIFF".getBytes()).putInt(36 + total * 4).put("WAVE".getBytes());
            hdr.put("fmt ".getBytes()).putInt(16).putShort((short) 1).putShort((short) 2)
               .putInt(RATE).putInt(RATE * 4).putShort((short) 4).putShort((short) 16);
            hdr.put("data".getBytes()).putInt(total * 4);
            os.write(hdr.array());
            short[] buf = new short[2048];
            byte[] bytes = new byte[4096];
            int done = 0;
            while (done < total) {
                int n = Math.min(1024, total - done);
                Native.nRender(1, buf, n);
                for (int i = 0; i < n; i++) {                    // a three-second fade at the end
                    int left = total - (done + i);
                    if (left < fadeFrames) {
                        float g = (float) left / fadeFrames;
                        buf[2 * i] = (short) (buf[2 * i] * g);
                        buf[2 * i + 1] = (short) (buf[2 * i + 1] * g);
                    }
                }
                ByteBuffer.wrap(bytes).order(ByteOrder.LITTLE_ENDIAN).asShortBuffer().put(buf, 0, n * 2);
                os.write(bytes, 0, n * 4);
                done += n;
            }
            ok = true;
        } finally {
            if (!ok) cr.delete(uri, null, null);
        }
        cv.clear();
        cv.put(MediaStore.Audio.Media.IS_PENDING, 0);
        cr.update(uri, cv, null, null);
        return uri;
    }

    private void offerShare(final Uri uri) {
        new AlertDialog.Builder(this, DIALOG).setTitle("Saved")
                .setMessage("The file is in your Music folder, under Sonorine.")
                .setPositiveButton("Share it", (d, w) -> {
                    Intent send = new Intent(Intent.ACTION_SEND).setType("audio/x-wav")
                            .putExtra(Intent.EXTRA_STREAM, uri)
                            .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
                    startActivity(Intent.createChooser(send, "Share the song"));
                })
                .setNegativeButton("Done", null).show();
    }
}
