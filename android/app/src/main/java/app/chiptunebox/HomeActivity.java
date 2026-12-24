package app.chiptunebox;

import android.annotation.SuppressLint;
import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.media.AudioManager;
import android.os.Bundle;
import android.provider.Settings;
import android.view.View;
import android.view.WindowManager;
import android.webkit.JavascriptInterface;
import android.webkit.WebResourceRequest;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;

/** The Echo Show's home screen: clock, weather, tide and radio, drawn by assets/home.html. */
public class HomeActivity extends Activity {
    private WebView web;
    private Boolean night;

    @SuppressLint("SetJavaScriptEnabled")
    @Override
    protected void onCreate(Bundle b) {
        super.onCreate(b);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        setVolumeControlStream(AudioManager.STREAM_MUSIC);
        web = new WebView(this);
        web.setBackgroundColor(0xFF0B1016);
        WebSettings s = web.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        s.setTextZoom(100);
        web.setWebViewClient(new WebViewClient() {
            @Override public boolean shouldOverrideUrlLoading(WebView v, WebResourceRequest r) { return true; }  // never leave the home page
        });
        web.addJavascriptInterface(new Bridge(), "Home");
        web.loadUrl("file:///android_asset/home.html");
        setContentView(web);
    }

    @Override
    public void onWindowFocusChanged(boolean focus) {
        super.onWindowFocusChanged(focus);
        if (focus) getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                | View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION);
    }

    @Override public void onBackPressed() { web.evaluateJavascript("show('home')", null); }

    private class Bridge {
        @JavascriptInterface public void sonorine() { startActivity(new Intent(HomeActivity.this, MainActivity.class)); }
        @JavascriptInterface public void bluetooth() { startActivity(new Intent(Settings.ACTION_BLUETOOTH_SETTINGS)); }
        @JavascriptInterface public String stations() { return RadioService.stationsJson(getApplicationContext()); }
        @JavascriptInterface public String state() { return RadioService.state(); }
        @JavascriptInterface public void play(int i) { RadioService.play(HomeActivity.this, i); }
        @JavascriptInterface public void preview(String entry) { RadioService.preview(HomeActivity.this, entry); }
        @JavascriptInterface public void save(int i, String entry) {
            RadioService.stop(HomeActivity.this);
            RadioService.save(getApplicationContext(), i, entry);
        }
        @JavascriptInterface public void stop() { RadioService.stop(HomeActivity.this); }
        @JavascriptInterface public void volume(int dir) {
            ((AudioManager) getSystemService(Context.AUDIO_SERVICE)).adjustStreamVolume(AudioManager.STREAM_MUSIC,
                    dir > 0 ? AudioManager.ADJUST_RAISE : AudioManager.ADJUST_LOWER, AudioManager.FLAG_SHOW_UI);
        }
        @JavascriptInterface public void night(boolean on) {
            runOnUiThread(() -> {
                if (night != null && night == on) return;
                night = on;
                WindowManager.LayoutParams p = getWindow().getAttributes();
                p.screenBrightness = on ? 0.08f : WindowManager.LayoutParams.BRIGHTNESS_OVERRIDE_NONE;
                getWindow().setAttributes(p);
            });
        }
    }
}
