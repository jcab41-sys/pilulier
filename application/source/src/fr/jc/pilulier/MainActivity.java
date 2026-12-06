package fr.jc.pilulier;

import android.Manifest;
import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.graphics.Color;
import android.net.Uri;
import android.net.nsd.NsdManager;
import android.net.nsd.NsdServiceInfo;
import android.os.Build;
import android.os.Bundle;
import android.os.PowerManager;
import android.provider.Settings;
import android.speech.tts.TextToSpeech;
import android.webkit.JavascriptInterface;
import android.webkit.WebSettings;
import android.webkit.WebView;
import java.util.ArrayList;
import java.util.Locale;

public class MainActivity extends Activity {
  WebView web;
  TextToSpeech tts;
  NsdManager nsd;
  NsdManager.DiscoveryListener ecoute;

  @Override protected void onCreate(Bundle b) {
    super.onCreate(b);
    getWindow().setStatusBarColor(Color.parseColor("#2b6cb0"));
    web = new WebView(this);
    WebSettings s = web.getSettings();
    s.setJavaScriptEnabled(true);
    s.setDomStorageEnabled(true);
    s.setTextZoom(100);
    web.addJavascriptInterface(new Pont(), "Android");
    web.loadUrl("file:///android_asset/index.html");
    setContentView(web);
    tts = new TextToSpeech(this, st -> { if (st == TextToSpeech.SUCCESS) tts.setLanguage(Locale.FRANCE); });
    demanderPermissions();
    if (Outils.prefs(this).getBoolean("presence", true)) PresenceService.demarrer(this);
    android.content.IntentFilter f = new android.content.IntentFilter(android.app.DownloadManager.ACTION_DOWNLOAD_COMPLETE);
    if (Build.VERSION.SDK_INT >= 33) registerReceiver(finTelechargement, f, 2 /* RECEIVER_EXPORTED */);
    else registerReceiver(finTelechargement, f);
  }

  void demanderPermissions() {
    ArrayList<String> l = new ArrayList<>();
    if (Build.VERSION.SDK_INT >= 31 && checkSelfPermission(Manifest.permission.BLUETOOTH_ADVERTISE) != PackageManager.PERMISSION_GRANTED)
      l.add(Manifest.permission.BLUETOOTH_ADVERTISE);
    if (Build.VERSION.SDK_INT >= 33 && checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED)
      l.add(Manifest.permission.POST_NOTIFICATIONS);
    if (!l.isEmpty()) requestPermissions(l.toArray(new String[0]), 1);
  }

  @Override public void onRequestPermissionsResult(int c, String[] p, int[] r) {
    if (Outils.prefs(this).getBoolean("presence", true)) PresenceService.demarrer(this);
  }

  @Override protected void onResume() { super.onResume(); if (web != null) web.evaluateJavascript("window.retour&&retour()", null); }
  @Override protected void onDestroy() { try { unregisterReceiver(finTelechargement); } catch (Exception e) {} arreterRecherche(); if (tts != null) tts.shutdown(); super.onDestroy(); }
  @Override public void onBackPressed() { web.evaluateJavascript("window.retourArriere?retourArriere():false", v -> { if (!"true".equals(v)) finish(); }); }

  void arreterRecherche() {
    if (nsd != null && ecoute != null) { try { nsd.stopServiceDiscovery(ecoute); } catch (Exception e) {} }
    ecoute = null;
  }

  volatile boolean trouveDeja;

  void pilulierTrouve(String ip) {
    if (trouveDeja) return;
    trouveDeja = true;
    Outils.prefs(this).edit().putString("ip", ip).apply();
    runOnUiThread(() -> web.evaluateJavascript("trouve('" + ip + "')", null));
  }

  // ---- 2e méthode : on essaie toutes les adresses du Wi-Fi (192.168.x.1 à 254) ----
  void balayer() {
    new Thread(() -> {
      try {
        android.net.ConnectivityManager cm = (android.net.ConnectivityManager) getSystemService(CONNECTIVITY_SERVICE);
        android.net.LinkProperties lp = cm.getLinkProperties(cm.getActiveNetwork());
        String base = null;
        if (lp != null) for (android.net.LinkAddress la : lp.getLinkAddresses()) {
          java.net.InetAddress a = la.getAddress();
          if (a instanceof java.net.Inet4Address && !a.isLoopbackAddress()) {
            String h = a.getHostAddress();
            base = h.substring(0, h.lastIndexOf('.') + 1);
          }
        }
        if (base == null) return;
        java.util.concurrent.ExecutorService ex = java.util.concurrent.Executors.newFixedThreadPool(32);
        for (int i = 1; i < 255; i++) {
          final String ip = base + i;
          ex.execute(() -> {
            if (trouveDeja) return;
            String r = Outils.http("GET", "http://" + ip + "/api/etat", null, 700, 1500);
            if (r.contains("\"modeP\"")) pilulierTrouve(ip);
          });
        }
        ex.shutdown();
        ex.awaitTermination(40, java.util.concurrent.TimeUnit.SECONDS);
        if (!trouveDeja) runOnUiThread(() -> web.evaluateJavascript("pasTrouve()", null));
      } catch (Exception e) {}
    }).start();
  }

  // ---- recherche automatique du pilulier sur le Wi-Fi (mDNS + balayage) ----
  void chercher() {
    arreterRecherche();
    trouveDeja = false;
    balayer();
    nsd = (NsdManager) getSystemService(Context.NSD_SERVICE);
    ecoute = new NsdManager.DiscoveryListener() {
      public void onDiscoveryStarted(String t) {}
      public void onDiscoveryStopped(String t) {}
      public void onStartDiscoveryFailed(String t, int e) {}
      public void onStopDiscoveryFailed(String t, int e) {}
      public void onServiceLost(NsdServiceInfo i) {}
      public void onServiceFound(NsdServiceInfo i) {
        if (!i.getServiceName().toLowerCase().contains("pilulier")) return;
        nsd.resolveService(i, new NsdManager.ResolveListener() {
          public void onResolveFailed(NsdServiceInfo x, int e) {}
          public void onServiceResolved(NsdServiceInfo x) {
            pilulierTrouve(x.getHost().getHostAddress());
          }
        });
      }
    };
    try { nsd.discoverServices("_http._tcp", NsdManager.PROTOCOL_DNS_SD, ecoute); } catch (Exception e) {}
  }

  // ---- mise à jour de l'application depuis GitHub ----
  static final String URL_VERSION = "https://raw.githubusercontent.com/jcab41-sys/pilulier/main/release/version.json";
  long telechargement = -1;

  int monCode() {
    try { return getPackageManager().getPackageInfo(getPackageName(), 0).versionCode; } catch (Exception e) { return 0; }
  }

  void verifierMaj() {
    new Thread(() -> {
      String r = Outils.http("GET", URL_VERSION + "?t=" + System.currentTimeMillis() / 600000, null, 5000, 8000);
      if (r.equals("ERR")) return;
      String q = org.json.JSONObject.quote(r);
      runOnUiThread(() -> web.evaluateJavascript("majInfo(" + q + "," + monCode() + ")", null));
    }).start();
  }

  final android.content.BroadcastReceiver finTelechargement = new android.content.BroadcastReceiver() {
    @Override public void onReceive(android.content.Context c, Intent i) {
      long id = i.getLongExtra(android.app.DownloadManager.EXTRA_DOWNLOAD_ID, -2);
      if (id != telechargement) return;
      android.app.DownloadManager dm = (android.app.DownloadManager) getSystemService(DOWNLOAD_SERVICE);
      Uri u = dm.getUriForDownloadedFile(id);
      if (u == null) { web.evaluateJavascript("toast('Téléchargement échoué')", null); return; }
      Intent inst = new Intent(Intent.ACTION_VIEW).setDataAndType(u, "application/vnd.android.package-archive")
          .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_ACTIVITY_NEW_TASK);
      try { startActivity(inst); } catch (Exception e) { web.evaluateJavascript("toast('Installation impossible')", null); }
    }
  };

  void installerMaj(String url, String version) {
    if (Build.VERSION.SDK_INT >= 26 && !getPackageManager().canRequestPackageInstalls()) {
      web.evaluateJavascript("toast('Autorise « Pilulier » à installer, puis retouche Installer')", null);
      startActivity(new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES, Uri.parse("package:" + getPackageName())));
      return;
    }
    android.app.DownloadManager dm = (android.app.DownloadManager) getSystemService(DOWNLOAD_SERVICE);
    android.app.DownloadManager.Request rq = new android.app.DownloadManager.Request(Uri.parse(url))
        .setTitle("Pilulier " + version)
        .setMimeType("application/vnd.android.package-archive")
        .setNotificationVisibility(android.app.DownloadManager.Request.VISIBILITY_VISIBLE_NOTIFY_COMPLETED)
        .setDestinationInExternalFilesDir(this, android.os.Environment.DIRECTORY_DOWNLOADS, "Pilulier-" + version + ".apk");
    telechargement = dm.enqueue(rq);
    web.evaluateJavascript("toast('⬇️ Téléchargement de la nouvelle version…')", null);
  }

  class Pont {
    @JavascriptInterface public void verifierMaj() { MainActivity.this.verifierMaj(); }
    @JavascriptInterface public void installerMaj(String url, String v) { runOnUiThread(() -> MainActivity.this.installerMaj(url, v)); }
    @JavascriptInterface public String versionAppli() {
      try { return getPackageManager().getPackageInfo(getPackageName(), 0).versionName; } catch (Exception e) { return "?"; }
    }
    @JavascriptInterface public String ip() { return Outils.prefs(MainActivity.this).getString("ip", ""); }
    @JavascriptInterface public void setIp(String ip) { Outils.prefs(MainActivity.this).edit().putString("ip", ip.trim()).apply(); }
    @JavascriptInterface public void chercher() { runOnUiThread(MainActivity.this::chercher); }
    /** Requête sans bloquer l'écran : la réponse revient dans rep(id, texte). */
    @JavascriptInterface public void requete(final int id, final String methode, final String chemin, final String corps) {
      new Thread(() -> {
        String r = Outils.http(methode, Outils.base(MainActivity.this) + chemin, corps.isEmpty() && methode.equals("GET") ? null : corps);
        String q = org.json.JSONObject.quote(r);
        runOnUiThread(() -> web.evaluateJavascript("rep(" + id + "," + q + ")", null));
      }).start();
    }
    @JavascriptInterface public void parler(String t) { if (tts != null) tts.speak(t, TextToSpeech.QUEUE_FLUSH, null, "p"); }
    @JavascriptInterface public boolean presence() { return Outils.prefs(MainActivity.this).getBoolean("presence", true); }
    @JavascriptInterface public void setPresence(boolean on) {
      Outils.prefs(MainActivity.this).edit().putBoolean("presence", on).apply();
      if (on) { runOnUiThread(MainActivity.this::demanderPermissions); PresenceService.demarrer(MainActivity.this); }
      else PresenceService.arreter(MainActivity.this);
    }
    @JavascriptInterface public String etatService() { return PresenceService.etat; }
    @JavascriptInterface public void arreterAlarme() {
      startService(new Intent(MainActivity.this, PresenceService.class).setAction("SILENCE"));
    }
    @JavascriptInterface public boolean economieBatterie() {
      PowerManager pm = (PowerManager) getSystemService(POWER_SERVICE);
      return !pm.isIgnoringBatteryOptimizations(getPackageName());
    }
    @JavascriptInterface public void ouvrirBatterie() {
      try {
        Intent i = new Intent(Settings.ACTION_REQUEST_IGNORE_BATTERY_OPTIMIZATIONS, Uri.parse("package:" + getPackageName()));
        startActivity(i);
      } catch (Exception e) { startActivity(new Intent(Settings.ACTION_IGNORE_BATTERY_OPTIMIZATION_SETTINGS)); }
    }
    @JavascriptInterface public void ouvrirPageAvancee() {
      startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(Outils.base(MainActivity.this) + "/")));
    }
  }
}
