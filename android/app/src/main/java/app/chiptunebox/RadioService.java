package app.chiptunebox;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.media.AudioAttributes;
import android.media.AudioFocusRequest;
import android.media.AudioManager;
import android.media.MediaPlayer;
import android.net.wifi.WifiManager;
import android.os.Handler;
import android.os.IBinder;
import android.os.Looper;
import android.os.PowerManager;

import org.json.JSONArray;
import org.json.JSONObject;

import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.net.URLEncoder;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/** Plays a live station. Tries the listed addresses, then looks the call sign up on radio-browser.info. */
public class RadioService extends Service {
    private static volatile int sStation = -1;
    private static volatile String sStatus = "";

    private final Handler main = new Handler(Looper.getMainLooper());
    private MediaPlayer player;
    private WifiManager.WifiLock wifi;
    private AudioFocusRequest focus;
    private List<String> urls = new ArrayList<>();
    private int at, retries, turn;   // turn changes on every new request, so late callbacks are ignored

    static String state() { return (sStation < 0 ? "" : String.valueOf(sStation)) + "|" + sStatus; }

    static void play(Context c, int i) { c.startForegroundService(new Intent(c, RadioService.class).putExtra("station", i)); }

    static void stop(Context c) { c.stopService(new Intent(c, RadioService.class)); }

    static void preview(Context c, String entry) { c.startForegroundService(new Intent(c, RadioService.class).putExtra("entry", entry)); }

    /** The built-in list, with any buttons the owner has changed. */
    static String stationsJson(Context c) {
        try (InputStream in = c.getAssets().open("stations.json")) {
            JSONArray a = new JSONArray(read(in));
            SharedPreferences saved = c.getSharedPreferences("radio", Context.MODE_PRIVATE);
            for (int i = 0; i < a.length(); i++) {
                String s = saved.getString("station" + i, null);
                if (s != null) a.put(i, new JSONObject(s));
            }
            return a.toString();
        } catch (Exception e) { return "[]"; }
    }

    /** Keeps a new station on button i; an empty entry goes back to the built-in one. */
    static void save(Context c, int i, String entry) {
        SharedPreferences.Editor e = c.getSharedPreferences("radio", Context.MODE_PRIVATE).edit();
        if (entry.isEmpty()) e.remove("station" + i); else e.putString("station" + i, entry);
        e.commit();
    }

    private static String read(InputStream in) throws java.io.IOException {
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        byte[] buf = new byte[4096];
        for (int n; (n = in.read(buf)) > 0; ) out.write(buf, 0, n);
        return out.toString("UTF-8");
    }

    @Override public IBinder onBind(Intent i) { return null; }

    @Override
    public void onCreate() {
        super.onCreate();
        NotificationManager nm = getSystemService(NotificationManager.class);
        nm.createNotificationChannel(new NotificationChannel("radio", "Web radio", NotificationManager.IMPORTANCE_LOW));
        startForeground(7, new Notification.Builder(this, "radio").setSmallIcon(R.drawable.ic_stat_note).setContentTitle("Web radio").build());
        wifi = getApplicationContext().getSystemService(WifiManager.class).createWifiLock(WifiManager.WIFI_MODE_FULL_HIGH_PERF, "radio");
        wifi.acquire();
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        int i = intent == null ? -1 : intent.getIntExtra("station", -1);
        final String custom = intent == null ? null : intent.getStringExtra("entry");   // a search result being previewed
        if (i < 0 && custom == null) { stopSelf(); return START_NOT_STICKY; }
        if (!takeFocus()) { sStatus = "Audio is busy"; return START_NOT_STICKY; }
        final int mine = ++turn;
        release();
        sStation = i;
        sStatus = "Connecting\u2026";
        urls = new ArrayList<>();
        at = 0;
        retries = 0;
        new Thread(() -> {
            final List<String> found = new ArrayList<>();
            try {
                JSONObject s = custom != null ? new JSONObject(custom) : new JSONArray(stationsJson(this)).getJSONObject(i);
                JSONArray a = s.getJSONArray("urls");
                for (int k = 0; k < a.length(); k++) found.add(a.getString(k));
                if (!s.optBoolean("fixed")) lookUp(s.getString("call"), found);
            } catch (Exception e) {
                // no network or a bad entry: play whatever was listed
            }
            main.post(() -> {
                if (mine != turn) return;
                urls = found;
                connect(mine);
            });
        }).start();
        return START_NOT_STICKY;
    }

    private void lookUp(String call, List<String> into) throws Exception {
        URL u = new URL("https://all.api.radio-browser.info/json/stations/search?hidebroken=true&countrycode=US&limit=8&name=" + URLEncoder.encode(call, "UTF-8"));
        HttpURLConnection h = (HttpURLConnection) u.openConnection();
        h.setConnectTimeout(8000);
        h.setReadTimeout(8000);
        h.setRequestProperty("User-Agent", "EchoHome/1.0");
        try (InputStream in = h.getInputStream()) {
            JSONArray a = new JSONArray(read(in));
            for (int k = 0; k < a.length(); k++) {
                JSONObject s = a.getJSONObject(k);
                String url = s.optString("url_resolved");
                if (s.optString("name").toUpperCase(Locale.US).contains(call) && url.startsWith("http") && !into.contains(url)) into.add(url);
            }
        }
    }

    private void connect(final int mine) {
        release();
        if (at >= urls.size()) { sStatus = "Station unavailable"; return; }
        final MediaPlayer p = new MediaPlayer();
        player = p;
        final Runnable tooSlow = () -> { if (mine == turn && player == p) next(mine); };
        try {
            p.setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_MEDIA).setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build());
            p.setWakeMode(getApplicationContext(), PowerManager.PARTIAL_WAKE_LOCK);
            p.setDataSource(urls.get(at));
            p.setOnPreparedListener(m -> { if (mine == turn && player == p) { main.removeCallbacks(tooSlow); m.start(); sStatus = "Playing"; } });
            p.setOnErrorListener((m, what, extra) -> { main.removeCallbacks(tooSlow); if (mine == turn && player == p) lost(mine); return true; });
            p.setOnCompletionListener(m -> { if (mine == turn && player == p) lost(mine); });
            p.prepareAsync();
            main.postDelayed(tooSlow, 15000);
        } catch (Exception e) {
            next(mine);
        }
    }

    /** A stream that was playing gets three more tries (Wi-Fi drops) before moving to the next address. */
    private void lost(final int mine) {
        boolean wasPlaying = "Playing".equals(sStatus) || "Reconnecting\u2026".equals(sStatus);
        if (wasPlaying && retries++ < 3) {
            sStatus = "Reconnecting\u2026";
            release();
            main.postDelayed(() -> { if (mine == turn) connect(mine); }, 5000);
        } else next(mine);
    }

    private void next(int mine) {
        at++;
        retries = 0;
        sStatus = "Trying another address\u2026";
        connect(mine);
    }

    private boolean takeFocus() {
        AudioManager am = getSystemService(AudioManager.class);
        if (focus == null) focus = new AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN)
                .setOnAudioFocusChangeListener(change -> {
                    if (change == AudioManager.AUDIOFOCUS_LOSS) stopSelf();          // Sonorine (or anything else) started
                    else if (player != null) {
                        float v = change == AudioManager.AUDIOFOCUS_GAIN ? 1f : 0.15f;
                        player.setVolume(v, v);
                    }
                }, main).build();
        return am.requestAudioFocus(focus) == AudioManager.AUDIOFOCUS_REQUEST_GRANTED;
    }

    private void release() {
        if (player != null) { player.release(); player = null; }
    }

    @Override
    public void onDestroy() {
        turn++;
        release();
        if (wifi != null && wifi.isHeld()) wifi.release();
        if (focus != null) getSystemService(AudioManager.class).abandonAudioFocusRequest(focus);
        sStation = -1;
        sStatus = "";
        super.onDestroy();
    }
}
