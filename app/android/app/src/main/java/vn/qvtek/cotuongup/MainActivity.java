package vn.qvtek.cotuongup;

import android.Manifest;
import android.annotation.SuppressLint;
import android.app.Activity;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Bundle;
import android.speech.tts.TextToSpeech;
import android.webkit.JavascriptInterface;
import android.webkit.PermissionRequest;
import android.webkit.ValueCallback;
import android.webkit.WebChromeClient;
import android.webkit.WebSettings;
import android.webkit.WebView;

import java.util.Locale;

// The game page (same index.html as the website) in a WebView. The page finds window.CtuNative and
// sends its engine requests here instead of to its JavaScript worker; the C++ engine answers through
// window.__ctuEngine(channel, message). Pikafish (see Engine) is asked over UCI, its lines come back through
// window.__uci([...]), window.__uciExit() when it ends by itself.
public class MainActivity extends Activity {
    static { System.loadLibrary("ctu"); }

    private native void nativeInit();
    private native void nativePost(int ch, String req);
    private native void nativeStop(int ch);
    private native int nativeThreads();

    private static final int REQ_FILE = 1, REQ_CAMERA = 2;
    private WebView web;
    private Engine pika;
    private ValueCallback<Uri[]> fileCallback;
    private PermissionRequest pendingPermission;
    // "Chiếu tướng!" read by the phone's text-to-speech: Vietnamese if installed, else Chinese, else nothing
    private TextToSpeech tts;
    private volatile int ttsLang = 0; // 0 none, 1 Vietnamese, 2 Chinese

    @SuppressLint("SetJavaScriptEnabled")
    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        web = new WebView(this);
        WebSettings ws = web.getSettings();
        ws.setJavaScriptEnabled(true);
        ws.setDomStorageEnabled(true);
        ws.setAllowFileAccess(true);
        ws.setMediaPlaybackRequiresUserGesture(false);
        web.addJavascriptInterface(new Bridge(), "CtuNative");
        web.setWebChromeClient(new WebChromeClient() {
            // camera for the scan button
            @Override public void onPermissionRequest(PermissionRequest req) {
                runOnUiThread(() -> {
                    if (checkSelfPermission(Manifest.permission.CAMERA) == PackageManager.PERMISSION_GRANTED) req.grant(req.getResources());
                    else { pendingPermission = req; requestPermissions(new String[]{Manifest.permission.CAMERA}, REQ_CAMERA); }
                });
            }
            // picking a photo for the scan
            @Override public boolean onShowFileChooser(WebView v, ValueCallback<Uri[]> cb, FileChooserParams params) {
                if (fileCallback != null) fileCallback.onReceiveValue(null);
                fileCallback = cb;
                try { startActivityForResult(params.createIntent(), REQ_FILE); }
                catch (Exception e) { fileCallback = null; return false; }
                return true;
            }
        });
        setContentView(web);
        tts = new TextToSpeech(this, status -> {
            if (status != TextToSpeech.SUCCESS) return;
            if (tts.setLanguage(new Locale("vi", "VN")) >= TextToSpeech.LANG_AVAILABLE) ttsLang = 1;
            else if (tts.setLanguage(Locale.SIMPLIFIED_CHINESE) >= TextToSpeech.LANG_AVAILABLE) ttsLang = 2;
            tts.setSpeechRate(1.05f);
            tts.setPitch(0.9f);
        });
        nativeInit();
        pika = new Engine(this, new Engine.Listener() {
            @Override public void lines(String json) { js("window.__uci&&window.__uci(" + json + ")"); }
            @Override public void exit() { js("window.__uciExit&&window.__uciExit()"); }
        });
        if (state != null) web.restoreState(state);
        else web.loadUrl("file:///android_asset/index.html");
    }

    // Called on the engine thread with one reply line (a JSON object, also valid JavaScript).
    @SuppressWarnings("unused")
    void onEngine(int ch, String line) {
        runOnUiThread(() -> web.evaluateJavascript("window.__ctuEngine&&window.__ctuEngine(" + ch + "," + line + ")", null));
    }

    private void js(String code) { runOnUiThread(() -> web.evaluateJavascript(code, null)); }

    @Override protected void onPause() { super.onPause(); pika.pause(); }

    @Override protected void onResume() { super.onResume(); pika.resume(); }

    private class Bridge {
        @JavascriptInterface public void pikaStart() { pika.start(); }
        @JavascriptInterface public void pikaSend(String line) { if (line != null) pika.send(line); }
        @JavascriptInterface public void post(int ch, String req) { nativePost(ch, req); }
        @JavascriptInterface public void stop(int ch) { nativeStop(ch); }
        @JavascriptInterface public int threads() { return nativeThreads(); }
        // build number (GitHub Actions run number), compared with the latest release to offer an update
        @SuppressWarnings("deprecation")
        @JavascriptInterface public int build() {
            try { return getPackageManager().getPackageInfo(getPackageName(), 0).versionCode; } catch (Exception e) { return 0; }
        }
        // open the download of a new version in the browser; only this repo's release files
        @JavascriptInterface public void open(String url) {
            if (url == null || !url.startsWith("https://github.com/qvtek/co-tuong-up/releases/")) return;
            runOnUiThread(() -> { try { startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(url))); } catch (Exception ignored) {} });
        }
        @JavascriptInterface public void speak(String vi, String zh) {
            int l = ttsLang;
            if (l == 0 || tts == null) return;
            tts.speak(l == 1 ? vi : zh, TextToSpeech.QUEUE_FLUSH, null, "ctu");
        }
    }

    @Override protected void onDestroy() {
        pika.close();
        if (tts != null) tts.shutdown();
        super.onDestroy();
    }

    @Override protected void onSaveInstanceState(Bundle out) { super.onSaveInstanceState(out); web.saveState(out); }

    @Override protected void onActivityResult(int code, int result, Intent data) {
        super.onActivityResult(code, result, data);
        if (code == REQ_FILE && fileCallback != null) {
            fileCallback.onReceiveValue(WebChromeClient.FileChooserParams.parseResult(result, data));
            fileCallback = null;
        }
    }

    @Override public void onRequestPermissionsResult(int code, String[] perms, int[] res) {
        if (code == REQ_CAMERA && pendingPermission != null) {
            if (res.length > 0 && res[0] == PackageManager.PERMISSION_GRANTED) pendingPermission.grant(pendingPermission.getResources());
            else pendingPermission.deny();
            pendingPermission = null;
        }
    }

    @SuppressWarnings("deprecation")
    @Override public void onBackPressed() {
        // let the page close an open menu or dialog first (Escape), otherwise leave the app
        web.evaluateJavascript("(function(){var o=document.querySelector('#poolEd:not([hidden]),#modal:not([hidden]),#drawer:not([hidden]),#scan:not([hidden]),#snap:not([hidden])');"
            + "if(o){document.dispatchEvent(new KeyboardEvent('keydown',{key:'Escape',bubbles:true}));return 1}return 0})()", v -> {
            if (!"1".equals(v)) MainActivity.super.onBackPressed();
        });
    }
}
