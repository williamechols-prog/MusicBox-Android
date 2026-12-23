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
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.TextView;
import android.widget.Toast;

import java.io.IOException;
import java.io.OutputStream;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.ArrayList;
import java.util.List;

public class MainActivity extends Activity {
    // palette: a dark console with an amber accent
    private static final int BG = 0xFF0D1117, CARD = 0xFF161B22, EDGE = 0xFF30363D;
    private static final int TEXT = 0xFFE6EDF3, MUTED = 0xFF8B949E, AMBER = 0xFFF2A93B, TEAL = 0xFF3DD6C6, DARK = 0xFF0D1117;
    private static final int DIALOG = android.R.style.Theme_Material_Dialog_Alert;
    private static final int RATE = 44100;

    private SharedPreferences prefs;
    private final Handler handler = new Handler(Looper.getMainLooper());
    private TextView tvStyle, tvKey, tvCode, tvMode, tvVol, btnPlay, chipAuto;
    private TextView[] chips;
    private SeekBar seek;
    private volatile boolean exporting;

    // ---------------------------------------------------------------- small UI helpers
    private int dp(int v) { return Math.round(v * getResources().getDisplayMetrics().density); }

    private GradientDrawable round(int fill, int stroke, int radiusDp) {
        GradientDrawable d = new GradientDrawable();
        d.setColor(fill);
        d.setCornerRadius(dp(radiusDp));
        if (stroke != 0) d.setStroke(dp(1), stroke);
        return d;
    }

    private TextView label(String text, int sp, int color, boolean bold) {
        TextView t = new TextView(this);
        t.setText(text);
        t.setTextSize(sp);
        t.setTextColor(color);
        if (bold) t.setTypeface(Typeface.DEFAULT_BOLD);
        return t;
    }

    private TextView button(String text, boolean filled) {
        TextView t = label(text, 14, filled ? DARK : TEXT, true);
        t.setGravity(Gravity.CENTER);
        t.setPadding(dp(14), dp(12), dp(14), dp(12));
        t.setBackground(round(filled ? AMBER : CARD, filled ? 0 : EDGE, 12));
        t.setClickable(true);
        return t;
    }

    private LinearLayout.LayoutParams lp(int w, int h, float weight, int l, int t, int r, int b) {
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(w, h, weight);
        p.setMargins(dp(l), dp(t), dp(r), dp(b));
        return p;
    }

    private LinearLayout row() {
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
        final int styles = Native.nStyleCount();

        ScrollView scroll = new ScrollView(this);
        scroll.setBackgroundColor(BG);
        scroll.setFillViewport(true);
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setPadding(dp(18), dp(28), dp(18), dp(28));
        scroll.addView(root, new ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));

        TextView head = label("CHIPTUNE BOX", 13, AMBER, true);
        head.setLetterSpacing(0.25f);
        root.addView(head);
        root.addView(label("music that writes itself", 13, MUTED, false), lp(-2, -2, 0, 0, 2, 0, 16));

        // now playing
        LinearLayout card = new LinearLayout(this);
        card.setOrientation(LinearLayout.VERTICAL);
        card.setPadding(dp(20), dp(20), dp(20), dp(18));
        card.setBackground(round(CARD, EDGE, 18));
        tvStyle = label("", 32, TEXT, true);
        tvKey = label("", 15, TEAL, false);
        tvCode = label("", 15, TEXT, true);
        tvCode.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        tvMode = label("", 12, MUTED, false);
        card.addView(tvStyle);
        card.addView(tvKey, lp(-2, -2, 0, 0, 2, 0, 12));
        LinearLayout codeRow = row();
        codeRow.setGravity(Gravity.CENTER_VERTICAL);
        codeRow.addView(label("SONG CODE   ", 11, MUTED, true));
        codeRow.addView(tvCode);
        card.addView(codeRow);
        card.addView(tvMode, lp(-2, -2, 0, 0, 10, 0, 0));
        root.addView(card, lp(-1, -2, 0, 0, 0, 0, 14));

        // transport
        LinearLayout transport = row();
        TextView prev = button("\u25C0  Style", false);
        btnPlay = button("Play", true);
        TextView next = button("Style  \u25B6", false);
        transport.addView(prev, lp(0, -2, 1, 0, 0, 6, 0));
        transport.addView(btnPlay, lp(0, -2, 1.3f, 0, 0, 6, 0));
        transport.addView(next, lp(0, -2, 1, 0, 0, 0, 0));
        root.addView(transport, lp(-1, -2, 0, 0, 0, 0, 8));

        LinearLayout second = row();
        TextView newSong = button("New song", false);
        chipAuto = button("Auto", false);
        second.addView(newSong, lp(0, -2, 1, 0, 0, 6, 0));
        second.addView(chipAuto, lp(0, -2, 1, 0, 0, 0, 0));
        root.addView(second, lp(-1, -2, 0, 0, 0, 0, 16));

        // volume
        LinearLayout volRow = row();
        volRow.setGravity(Gravity.CENTER_VERTICAL);
        volRow.addView(label("VOLUME", 11, MUTED, true));
        tvVol = label("", 12, MUTED, false);
        tvVol.setGravity(Gravity.END);
        volRow.addView(tvVol, lp(0, -2, 1, 0, 0, 0, 0));
        root.addView(volRow);
        seek = new SeekBar(this);
        seek.setMax(255);
        seek.setProgress(prefs.getInt("vol", 128));
        root.addView(seek, lp(-1, -2, 0, 0, 2, 0, 18));

        // styles: Studio (real instruments) first, then Chip
        chips = new TextView[styles];
        addStyleGroup(root, "STUDIO  \u00b7  real instruments", Native.CHIP_STYLES, styles, true);
        addStyleGroup(root, "CHIP  \u00b7  retro synth", 0, Native.CHIP_STYLES, false);

        // songs
        root.addView(label("THIS SONG", 11, MUTED, true), lp(-2, -2, 0, 0, 14, 0, 8));
        LinearLayout tools1 = row();
        TextView save = button("Save", false);
        TextView share = button("Share", false);
        TextView export = button("Make WAV", false);
        tools1.addView(save, lp(0, -2, 1, 0, 0, 6, 0));
        tools1.addView(share, lp(0, -2, 1, 0, 0, 6, 0));
        tools1.addView(export, lp(0, -2, 1.2f, 0, 0, 0, 0));
        root.addView(tools1, lp(-1, -2, 0, 0, 0, 0, 8));
        LinearLayout tools2 = row();
        TextView mine = button("My songs", false);
        TextView load = button("Enter a code", false);
        TextView midi = button("Make MIDI", false);
        tools2.addView(mine, lp(0, -2, 1, 0, 0, 6, 0));
        tools2.addView(load, lp(0, -2, 1, 0, 0, 6, 0));
        tools2.addView(midi, lp(0, -2, 1, 0, 0, 0, 0));
        root.addView(tools2, lp(-1, -2, 0, 0, 0, 0, 8));
        TextView soundBtn = button("Sound stage: width, space, tone", false);
        root.addView(soundBtn, lp(-1, -2, 0, 0, 0, 0, 8));
        soundBtn.setOnClickListener(v -> showSoundStage());

        // actions
        btnPlay.setOnClickListener(v -> { askNotificationPermission(); PlayerService.cmd(this, PlayerService.A_TOGGLE); });
        newSong.setOnClickListener(v -> { askNotificationPermission(); PlayerService.cmd(this, PlayerService.A_NEXT); });
        prev.setOnClickListener(v -> stepStyle(-1));
        next.setOnClickListener(v -> stepStyle(1));
        chipAuto.setOnClickListener(v -> PlayerService.cmdAuto(this, !autoOn()));
        seek.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override public void onProgressChanged(SeekBar s, int p, boolean fromUser) {
                if (!fromUser) return;
                Native.nSetVolume(0, p);
                prefs.edit().putInt("vol", p).apply();
                tvVol.setText(p * 100 / 255 + " %");
            }
            @Override public void onStartTrackingTouch(SeekBar s) { }
            @Override public void onStopTrackingTouch(SeekBar s) { }
        });
        save.setOnClickListener(v -> saveSong());
        share.setOnClickListener(v -> shareSong());
        export.setOnClickListener(v -> askExportLength());
        mine.setOnClickListener(v -> showSaved());
        load.setOnClickListener(v -> askCode());
        midi.setOnClickListener(v -> exportMidi());

        setContentView(scroll);
        handleIntent(getIntent());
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

    // ---------------------------------------------------------------- style picking
    private void addStyleGroup(LinearLayout root, String title, int from, int to, boolean studio) {
        root.addView(label(title, 11, MUTED, true), lp(-2, -2, 0, 0, studio ? 0 : 16, 0, 8));
        LinearLayout line = null;
        int col = 0;
        for (int i = from; i < to; i++, col++) {
            if (col % 3 == 0) {
                line = row();
                root.addView(line, lp(-1, -2, 0, 0, 0, 0, 6));
            }
            TextView c = label(Native.nStyleName(i), 13, TEXT, true);
            c.setGravity(Gravity.CENTER);
            c.setPadding(dp(4), dp(12), dp(4), dp(12));
            c.setSingleLine(true);
            c.setClickable(true);
            final int idx = i;
            c.setOnClickListener(v -> pickStyle(idx));
            line.addView(c, lp(0, -2, 1, col % 3 == 0 ? 0 : 3, 0, col % 3 == 2 ? 0 : 3, 0));
            chips[i] = c;
        }
    }

    private boolean styleAvailable(int style) { return style < Native.CHIP_STYLES || Native.nFontReady(); }

    private int pendingStyle = -1;
    private long pendingUntil = 0;

    private void showPending(int style) {   // light the chip the moment it is touched, before the song change finishes
        pendingStyle = style; pendingUntil = android.os.SystemClock.uptimeMillis() + 6000;
        refresh();
    }

    private void pickStyle(int style) {
        if (!styleAvailable(style)) {
            toast(FontStore.isMissing() ? "This build has no sound bank, so only the Chip styles work"
                                        : "The sound bank is still loading. Try again in a moment");
            return;
        }
        showPending(style);
        PlayerService.cmdStyle(this, style);
    }

    private void stepStyle(int dir) {
        int n = Native.nStyleCount();
        int[] order = new int[n];
        int k = 0;
        for (int i = Native.CHIP_STYLES; i < n; i++) order[k++] = i;
        for (int i = 0; i < Native.CHIP_STYLES; i++) order[k++] = i;
        int cur = currentStyle(), pos = 0;
        for (int i = 0; i < n; i++) if (order[i] == cur) pos = i;
        for (int t = 0; t < n; t++) {
            pos = (pos + dir + n) % n;
            if (styleAvailable(order[pos])) { showPending(order[pos]); PlayerService.cmdStyle(this, order[pos]); return; }
        }
    }

    // ---------------------------------------------------------------- state
    private int currentStyle() {
        if (PlayerService.sStarted) return Native.nInfo(0)[0];
        return prefs.getInt("style", 0);
    }

    private boolean autoOn() {
        if (PlayerService.sStarted) return Native.nInfo(0)[4] == 1;
        return prefs.getBoolean("auto", true);
    }

    private void refresh() {
        boolean started = PlayerService.sStarted;
        int[] info = Native.nInfo(0);
        int style = started ? info[0] : prefs.getInt("style", 0);
        if (pendingStyle >= 0) {
            if ((started && info[0] == pendingStyle) || android.os.SystemClock.uptimeMillis() > pendingUntil) pendingStyle = -1;
            else style = pendingStyle;
        }
        boolean auto = started ? info[4] == 1 : prefs.getBoolean("auto", true);
        tvStyle.setText(Native.nStyleName(style));
        tvKey.setText(started ? "Key of " + SongCode.keyName(info[2]) + "   \u00b7   " + info[3] + " bpm" : "Press play to start");
        tvCode.setText(started ? SongCode.encode(info[0], info[1]) : "\u2014");
        tvMode.setText(auto ? "AUTO: it moves to a new style every few minutes" : "LOCKED: it stays in this style");
        btnPlay.setText(PlayerService.sPlaying ? "Pause" : "Play");
        tvVol.setText(seek.getProgress() * 100 / 255 + " %");
        for (int i = 0; i < chips.length; i++) {
            boolean sel = i == style;
            chips[i].setBackground(round(sel ? (auto ? TEAL : AMBER) : CARD, sel ? 0 : EDGE, 12));
            chips[i].setTextColor(sel ? DARK : (i >= Native.CHIP_STYLES && !Native.nFontReady() ? MUTED : TEXT));
        }
        chipAuto.setBackground(round(auto ? TEAL : CARD, auto ? 0 : EDGE, 12));
        chipAuto.setTextColor(auto ? DARK : TEXT);
        chipAuto.setText(auto ? "Auto: on" : "Auto: off");
    }

    private void showSoundStage() {
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setPadding(dp(20), dp(8), dp(20), dp(4));
        addStageSlider(box, "Width", "st_w", 200, 100, "Narrow = mono, 100 = normal, high = wide separation");
        addStageSlider(box, "Space", "st_s", 200, 100, "How much room and echo surrounds the music");
        addStageSlider(box, "Tone", "st_t", 12, 6, "Darker to brighter (the middle is neutral)");
        TextView note = label("Width works on every style. Space and Tone work on the Studio styles.", 12, MUTED, false);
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
        if (!"chiptunebox".equals(d.getScheme())) return;
        int[] r = SongCode.decode(d.toString(), Native.nStyleCount());
        if (r == null) { toast("That song code is not valid"); return; }
        PlayerService.cmdRecipe(this, r[0], r[1]);
    }

    // ---------------------------------------------------------------- saving and sharing songs
    private String songName(int style, int key, int bpm) {
        return Native.nStyleName(style) + " in " + SongCode.keyName(key) + ", " + bpm + " bpm";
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
        String text = "Chiptune Box: " + songName(info[0], info[2], info[3]) + "\nSong code: " + code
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
                    int[] r = SongCode.decode(list.get(which)[0], Native.nStyleCount());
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
                int[] r = SongCode.decode(cd.getItemAt(0).getText().toString(), Native.nStyleCount());
                if (r != null) in.setText(SongCode.encode(r[0], r[1]));
            }
        } catch (RuntimeException ignored) { }
        new AlertDialog.Builder(this, DIALOG).setTitle("Play a song from its code")
                .setMessage("Type or paste a code, or a whole shared message.")
                .setView(in)
                .setPositiveButton("Play", (d, w) -> {
                    int[] r = SongCode.decode(in.getText().toString(), Native.nStyleCount());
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
        final boolean studio = cur[0] >= Native.CHIP_STYLES;
        final String[] names = studio ? new String[] {"The whole song", "1 minute", "2 minutes", "3 minutes", "5 minutes"}
                                      : new String[] {"1 minute", "2 minutes", "3 minutes", "5 minutes"};
        final int[] secs = studio ? new int[] {0, 60, 120, 180, 300} : new int[] {60, 120, 180, 300};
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
        if (info[0] < Native.CHIP_STYLES) { toast("MIDI files are for the Studio styles"); return; }
        try {
            byte[] data = Native.nMidi(info[0], info[1]);
            if (data == null) { toast("Could not make the MIDI file"); return; }
            String name = Native.nStyleName(info[0]).replace(' ', '_') + "_" + SongCode.encode(info[0], info[1]) + ".mid";
            ContentValues cv = new ContentValues();
            cv.put(MediaStore.Audio.Media.DISPLAY_NAME, name);
            cv.put(MediaStore.Audio.Media.MIME_TYPE, "audio/midi");
            cv.put(MediaStore.Audio.Media.RELATIVE_PATH, Environment.DIRECTORY_MUSIC + "/ChiptuneBox");
            ContentResolver cr = getContentResolver();
            Uri uri = cr.insert(MediaStore.Audio.Media.EXTERNAL_CONTENT_URI, cv);
            if (uri == null) throw new IOException("the phone would not create the file");
            try (OutputStream os = cr.openOutputStream(uri)) {
                if (os == null) throw new IOException("could not open the file");
                os.write(data);
            }
            new AlertDialog.Builder(this, DIALOG).setTitle("Saved")
                    .setMessage("The MIDI file is in your Music folder, under ChiptuneBox. Open it in any music app to change the instruments or edit the notes.")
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
        cv.put(MediaStore.Audio.Media.RELATIVE_PATH, Environment.DIRECTORY_MUSIC + "/ChiptuneBox");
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
                .setMessage("The file is in your Music folder, under ChiptuneBox.")
                .setPositiveButton("Share it", (d, w) -> {
                    Intent send = new Intent(Intent.ACTION_SEND).setType("audio/x-wav")
                            .putExtra(Intent.EXTRA_STREAM, uri)
                            .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
                    startActivity(Intent.createChooser(send, "Share the song"));
                })
                .setNegativeButton("Done", null).show();
    }
}
