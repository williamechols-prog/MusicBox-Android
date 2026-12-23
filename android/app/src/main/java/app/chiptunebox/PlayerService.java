package app.chiptunebox;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.Service;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.SharedPreferences;
import android.content.pm.ServiceInfo;
import android.graphics.drawable.Icon;
import android.media.AudioAttributes;
import android.media.AudioFocusRequest;
import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioTrack;
import android.media.MediaMetadata;
import android.media.session.MediaSession;
import android.media.session.PlaybackState;
import android.os.Build;
import android.os.Handler;
import android.os.IBinder;
import android.os.Looper;
import android.os.PowerManager;

import java.util.Random;

/**
 * Plays the music in the background: a foreground service with a media notification and lock-screen
 * controls. The UI talks to it with intents (see the cmd helpers) and reads the song from Native.
 */
public class PlayerService extends Service {
    static final String A_TOGGLE = "app.chiptunebox.TOGGLE";
    static final String A_PLAY = "app.chiptunebox.PLAY";
    static final String A_NEXT = "app.chiptunebox.NEXT";        // a new song in the same style
    static final String A_STOP = "app.chiptunebox.STOP";
    static final String A_STYLE = "app.chiptunebox.STYLE";
    static final String A_RECIPE = "app.chiptunebox.RECIPE";    // a saved or shared song
    static final String A_AUTO = "app.chiptunebox.AUTO";
    static final String X_STYLE = "style", X_SEED = "seed", X_AUTO = "auto";

    static final String PREFS = "cb";
    private static final String CHANNEL = "playback";
    private static final int NOTIF_ID = 1;
    private static final int RATE = 44100;
    private static final int CHUNK = 1024;

    static volatile boolean sStarted, sPlaying;

    private final Object lock = new Object();
    private final Random rnd = new Random();
    private Thread thread;
    private volatile boolean running;
    private volatile boolean wantPlay;
    private volatile float duck = 1f;
    private boolean resumeOnFocus;

    private AudioManager am;
    private AudioFocusRequest focusReq;
    private AudioAttributes attrs;
    private MediaSession session;
    private PowerManager.WakeLock wake;
    private SharedPreferences prefs;
    private Handler main;
    private int shownStyle = -1, shownSeed = 0;
    private boolean shownPlaying;

    // ---------------------------------------------------------------- commands from the UI
    static void cmd(Context c, String action) {
        c.startForegroundService(new Intent(c, PlayerService.class).setAction(action));
    }

    static void cmdStyle(Context c, int style) {
        c.getSharedPreferences(PREFS, MODE_PRIVATE).edit().putBoolean("auto", false).putInt("style", style).apply();
        c.startForegroundService(new Intent(c, PlayerService.class).setAction(A_STYLE).putExtra(X_STYLE, style));
    }

    static void cmdRecipe(Context c, int style, int seed) {
        c.getSharedPreferences(PREFS, MODE_PRIVATE).edit().putBoolean("auto", false).putInt("style", style).apply();
        c.startForegroundService(new Intent(c, PlayerService.class).setAction(A_RECIPE)
                .putExtra(X_STYLE, style).putExtra(X_SEED, seed));
    }

    static void cmdAuto(Context c, boolean on) {
        c.getSharedPreferences(PREFS, MODE_PRIVATE).edit().putBoolean("auto", on).apply();
        c.startForegroundService(new Intent(c, PlayerService.class).setAction(A_AUTO).putExtra(X_AUTO, on));
    }

    // ---------------------------------------------------------------- lifecycle
    @Override
    public void onCreate() {
        super.onCreate();
        Native.ensure();
        main = new Handler(Looper.getMainLooper());
        prefs = getSharedPreferences(PREFS, MODE_PRIVATE);
        am = (AudioManager) getSystemService(AUDIO_SERVICE);
        attrs = new AudioAttributes.Builder()
                .setUsage(AudioAttributes.USAGE_MEDIA)
                .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build();

        NotificationChannel ch = new NotificationChannel(CHANNEL, "Playback", NotificationManager.IMPORTANCE_LOW);
        ch.setShowBadge(false);
        ((NotificationManager) getSystemService(NOTIFICATION_SERVICE)).createNotificationChannel(ch);

        session = new MediaSession(this, "ChiptuneBox");
        session.setCallback(new MediaSession.Callback() {
            @Override public void onPlay() { playNow(); }
            @Override public void onPause() { pauseNow(); }
            @Override public void onSkipToNext() { newSong(); }
            @Override public void onStop() { stopAll(); }
        });
        session.setActive(true);

        PowerManager pm = (PowerManager) getSystemService(POWER_SERVICE);
        wake = pm.newWakeLock(PowerManager.PARTIAL_WAKE_LOCK, "chiptunebox:play");
        wake.setReferenceCounted(false);

        IntentFilter noisyFilter = new IntentFilter(AudioManager.ACTION_AUDIO_BECOMING_NOISY);
        if (Build.VERSION.SDK_INT >= 33) registerReceiver(noisy, noisyFilter, Context.RECEIVER_NOT_EXPORTED);
        else registerReceiver(noisy, noisyFilter);
        main.postDelayed(ticker, 1000);
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        // a foreground service has to show its notification right away
        startForeground(NOTIF_ID, buildNotification(), ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PLAYBACK);
        String a = intent == null ? A_PLAY : intent.getAction();
        if (a == null) a = A_PLAY;
        switch (a) {
            case A_TOGGLE:
                if (wantPlay) pauseNow(); else playNow();
                break;
            case A_NEXT:
                newSong();
                break;
            case A_STYLE:
                if (intent != null) setStyle(intent.getIntExtra(X_STYLE, 0));
                break;
            case A_RECIPE:
                if (intent != null) playRecipe(intent.getIntExtra(X_STYLE, 0), intent.getIntExtra(X_SEED, 1));
                break;
            case A_AUTO:
                if (intent != null) setAuto(intent.getBooleanExtra(X_AUTO, true));
                break;
            case A_STOP:
                stopAll();
                return START_NOT_STICKY;
            default:
                playNow();
        }
        refreshNotification();
        return START_NOT_STICKY;
    }

    @Override public IBinder onBind(Intent intent) { return null; }

    @Override
    public void onDestroy() {
        main.removeCallbacks(ticker);
        running = false;
        wantPlay = false;
        synchronized (lock) { lock.notifyAll(); }
        try { unregisterReceiver(noisy); } catch (RuntimeException ignored) { }
        if (wake.isHeld()) wake.release();
        if (focusReq != null) am.abandonAudioFocusRequest(focusReq);
        session.setActive(false);
        session.release();
        sStarted = false;
        sPlaying = false;
        super.onDestroy();
    }

    // ---------------------------------------------------------------- playback control
    private void ensureEngine() {
        if (sStarted) return;
        Native.nSetVolume(0, prefs.getInt("vol", 128));
        Native.applyStage(prefs, 0);
        boolean auto = prefs.getBoolean("auto", true);
        boolean studioOk = FontStore.ensure(getApplicationContext());
        Native.migrate(prefs);
        int style = prefs.getInt("style", studioOk ? rnd.nextInt(Native.STUDIO_COUNT) : (Native.RETRO | Native.RETRO_IDS[rnd.nextInt(Native.RETRO_IDS.length)]));
        if ((style & 31) >= Native.STUDIO_COUNT) style = 0;
        if (Native.isRetro(style) && !Native.retroHas(style & 31)) style = Native.switchMode(style, true);
        if (!studioOk) style = Native.switchMode(style, true);
        Native.nStart(0, style, Native.randomSeed(rnd), auto);
        sStarted = true;
        running = true;
        thread = new Thread(this::audioLoop, "chiptune-audio");
        thread.setPriority(Thread.MAX_PRIORITY);
        thread.start();
    }

    private void playNow() {
        ensureEngine();
        if (focusReq == null) {
            focusReq = new AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN)
                    .setAudioAttributes(attrs)
                    .setOnAudioFocusChangeListener(focusListener, main).build();
        }
        if (am.requestAudioFocus(focusReq) != AudioManager.AUDIOFOCUS_REQUEST_GRANTED) return;
        if (!wake.isHeld()) wake.acquire();
        duck = 1f;
        wantPlay = true;
        sPlaying = true;
        synchronized (lock) { lock.notifyAll(); }
        refreshNotification();
    }

    private void pauseNow() {
        wantPlay = false;
        sPlaying = false;
        resumeOnFocus = false;
        if (wake.isHeld()) wake.release();
        refreshNotification();
    }

    private void newSong() {
        ensureEngine();
        int[] info = Native.nInfo(0);
        Native.nRequest(0, info[0], Native.randomSeed(rnd));
        if (!wantPlay) playNow();
    }

    private void setStyle(int style) {
        ensureEngine();
        Native.nSetAuto(0, false);
        prefs.edit().putBoolean("auto", false).putInt("style", style).apply();
        Native.nRequest(0, style, Native.randomSeed(rnd));
        if (!wantPlay) playNow();
    }

    private void playRecipe(int style, int seed) {
        ensureEngine();
        Native.nSetAuto(0, false);
        prefs.edit().putBoolean("auto", false).putInt("style", style).apply();
        Native.nRequest(0, style, seed);
        if (!wantPlay) playNow();
    }

    private void setAuto(boolean on) {
        ensureEngine();
        Native.nSetAuto(0, on);
        prefs.edit().putBoolean("auto", on).apply();
    }

    private void stopAll() {
        wantPlay = false;
        sPlaying = false;
        running = false;
        synchronized (lock) { lock.notifyAll(); }
        stopForeground(true);
        stopSelf();
    }

    // ---------------------------------------------------------------- audio thread
    private void audioLoop() {
        short[] buf = new short[CHUNK * 2];
        int minBuf = AudioTrack.getMinBufferSize(RATE, AudioFormat.CHANNEL_OUT_STEREO, AudioFormat.ENCODING_PCM_16BIT);
        AudioTrack t = new AudioTrack.Builder()
                .setAudioAttributes(attrs)
                .setAudioFormat(new AudioFormat.Builder()
                        .setEncoding(AudioFormat.ENCODING_PCM_16BIT)
                        .setSampleRate(RATE)
                        .setChannelMask(AudioFormat.CHANNEL_OUT_STEREO).build())
                .setBufferSizeInBytes(Math.max(minBuf, 4 * 8192))
                .setTransferMode(AudioTrack.MODE_STREAM)
                .build();
        float gain = 0f;
        boolean trackPlaying = false;
        while (running) {
            if (!wantPlay && gain <= 0.0001f) {
                if (trackPlaying) { t.pause(); t.flush(); trackPlaying = false; }
                synchronized (lock) {
                    try {
                        while (running && !wantPlay) lock.wait(500);
                    } catch (InterruptedException e) {
                        break;
                    }
                }
                continue;
            }
            if (!trackPlaying) { t.play(); trackPlaying = true; }
            Native.nRender(0, buf, CHUNK);
            float target = wantPlay ? duck : 0f;
            float next = target > gain ? Math.min(target, gain + 0.1f) : Math.max(target, gain - 0.1f);
            if (gain != 1f || next != 1f) {
                for (int i = 0; i < CHUNK; i++) {
                    float g = gain + (next - gain) * i / CHUNK;
                    buf[2 * i] = (short) (buf[2 * i] * g);
                    buf[2 * i + 1] = (short) (buf[2 * i + 1] * g);
                }
            }
            gain = next;
            if (t.write(buf, 0, buf.length) < 0) break;
        }
        try { t.stop(); } catch (IllegalStateException ignored) { }
        t.release();
    }

    // ---------------------------------------------------------------- system events
    private final AudioManager.OnAudioFocusChangeListener focusListener = change -> {
        switch (change) {
            case AudioManager.AUDIOFOCUS_LOSS:
                pauseNow();
                break;
            case AudioManager.AUDIOFOCUS_LOSS_TRANSIENT:
                resumeOnFocus = wantPlay;
                wantPlay = false;
                sPlaying = false;
                refreshNotification();
                break;
            case AudioManager.AUDIOFOCUS_LOSS_TRANSIENT_CAN_DUCK:
                duck = 0.3f;
                break;
            case AudioManager.AUDIOFOCUS_GAIN:
                duck = 1f;
                if (resumeOnFocus) {
                    resumeOnFocus = false;
                    wantPlay = true;
                    sPlaying = true;
                    synchronized (lock) { lock.notifyAll(); }
                    refreshNotification();
                }
                break;
            default:
                break;
        }
    };

    private final BroadcastReceiver noisy = new BroadcastReceiver() {
        @Override public void onReceive(Context context, Intent intent) { pauseNow(); }
    };

    /** Keeps the notification and lock screen in step with the song (it can change by itself in auto mode). */
    private final Runnable ticker = new Runnable() {
        @Override public void run() {
            if (sStarted) {
                int[] info = Native.nInfo(0);
                if (info[0] != shownStyle || info[1] != shownSeed || wantPlay != shownPlaying) refreshNotification();
                if (prefs.getInt("style", -1) != info[0] && prefs.getBoolean("auto", true)) prefs.edit().putInt("style", info[0]).apply();
            }
            main.postDelayed(this, 1000);
        }
    };

    // ---------------------------------------------------------------- notification
    private PendingIntent actionIntent(String action, int code) {
        Intent i = new Intent(this, PlayerService.class).setAction(action);
        return PendingIntent.getForegroundService(this, code, i, PendingIntent.FLAG_IMMUTABLE | PendingIntent.FLAG_UPDATE_CURRENT);
    }

    private Notification.Action action(int icon, String label, String act, int code) {
        return new Notification.Action.Builder(Icon.createWithResource(this, icon), label, actionIntent(act, code)).build();
    }

    private Notification buildNotification() {
        String title = "Sonorine";
        String text = "Ready";
        if (sStarted) {
            int[] info = Native.nInfo(0);
            title = Native.nStyleName(info[0]) + (Native.isRetro(info[0]) ? " (Retro)" : "") + " in " + SongCode.keyName(info[2]);
            text = info[3] + " bpm" + (info[4] == 1 ? "  \u00b7  auto" : "") + "  \u00b7  " + SongCode.encode(info[0], info[1]);
            shownStyle = info[0];
            shownSeed = info[1];
        }
        boolean playing = wantPlay;
        shownPlaying = playing;
        PendingIntent open = PendingIntent.getActivity(this, 0, new Intent(this, MainActivity.class),
                PendingIntent.FLAG_IMMUTABLE | PendingIntent.FLAG_UPDATE_CURRENT);
        Notification.Builder b = new Notification.Builder(this, CHANNEL)
                .setSmallIcon(R.drawable.ic_stat_note)
                .setContentTitle(title)
                .setContentText(text)
                .setContentIntent(open)
                .setOngoing(playing)
                .setOnlyAlertOnce(true)
                .setVisibility(Notification.VISIBILITY_PUBLIC)
                .addAction(action(playing ? android.R.drawable.ic_media_pause : android.R.drawable.ic_media_play,
                        playing ? "Pause" : "Play", A_TOGGLE, 1))
                .addAction(action(android.R.drawable.ic_media_next, "New song", A_NEXT, 2))
                .addAction(action(android.R.drawable.ic_menu_close_clear_cancel, "Stop", A_STOP, 3))
                .setStyle(new Notification.MediaStyle()
                        .setMediaSession(session.getSessionToken())
                        .setShowActionsInCompactView(0, 1, 2));

        session.setMetadata(new MediaMetadata.Builder()
                .putString(MediaMetadata.METADATA_KEY_TITLE, title)
                .putString(MediaMetadata.METADATA_KEY_ARTIST, "Sonorine")
                .build());
        session.setPlaybackState(new PlaybackState.Builder()
                .setActions(PlaybackState.ACTION_PLAY | PlaybackState.ACTION_PAUSE | PlaybackState.ACTION_PLAY_PAUSE
                        | PlaybackState.ACTION_SKIP_TO_NEXT | PlaybackState.ACTION_STOP)
                .setState(playing ? PlaybackState.STATE_PLAYING : PlaybackState.STATE_PAUSED,
                        PlaybackState.PLAYBACK_POSITION_UNKNOWN, 1f)
                .build());
        return b.build();
    }

    private void refreshNotification() {
        ((NotificationManager) getSystemService(NOTIFICATION_SERVICE)).notify(NOTIF_ID, buildNotification());
    }
}
