package fr.jc.pilulier;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.Service;
import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothManager;
import android.bluetooth.le.AdvertiseCallback;
import android.bluetooth.le.AdvertiseData;
import android.bluetooth.le.AdvertiseSettings;
import android.bluetooth.le.BluetoothLeAdvertiser;
import android.content.Context;
import android.content.Intent;
import android.content.pm.ServiceInfo;
import android.media.AudioAttributes;
import android.net.Uri;
import android.os.Build;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.IBinder;
import android.os.ParcelUuid;
import android.speech.tts.TextToSpeech;
import org.json.JSONObject;
import java.util.Locale;
import java.util.UUID;

/**
 * Tourne en fond :
 *  1) le téléphone émet un petit signal Bluetooth que le pilulier reconnaît (présence) ;
 *  2) toutes les 30 s, demande l'état au pilulier : s'il annonce « tu viens d'arriver »,
 *     le téléphone sonne et parle.
 */
public class PresenceService extends Service {
  static final UUID UUID_TEL = UUID.fromString("6f1e0001-5049-4c55-4c49-455200000001");
  static final String CANAL_FOND = "fond", CANAL_ALERTE = "alerte2";
  static volatile String etat = "arrêté";

  BluetoothLeAdvertiser emetteur;
  Handler h;
  HandlerThread fil;
  TextToSpeech tts;
  int derniereRelance = -1;
  String dernierEtat = "";

  static void demarrer(Context c) {
    Intent i = new Intent(c, PresenceService.class);
    try { if (Build.VERSION.SDK_INT >= 26) c.startForegroundService(i); else c.startService(i); } catch (Exception e) { etat = "impossible de démarrer"; }
  }
  static void arreter(Context c) { c.stopService(new Intent(c, PresenceService.class)); etat = "arrêté"; }

  @Override public void onCreate() {
    super.onCreate();
    NotificationManager nm = getSystemService(NotificationManager.class);
    NotificationChannel fond = new NotificationChannel(CANAL_FOND, "Pilulier en veille", NotificationManager.IMPORTANCE_MIN);
    fond.setShowBadge(false);
    nm.createNotificationChannel(fond);
    NotificationChannel al = new NotificationChannel(CANAL_ALERTE, "Rappel médicament", NotificationManager.IMPORTANCE_HIGH);
    al.enableVibration(true);
    al.setVibrationPattern(new long[]{0, 600, 300, 600, 300, 600});
    nm.createNotificationChannel(al);

    Notification n = new Notification.Builder(this, CANAL_FOND)
        .setSmallIcon(android.R.drawable.ic_lock_idle_alarm)
        .setContentTitle("Pilulier")
        .setContentText("Le pilulier sait quand tu es à la maison")
        .setContentIntent(ouvrirAppli())
        .setOngoing(true).build();
    if (Build.VERSION.SDK_INT >= 29) startForeground(1, n, ServiceInfo.FOREGROUND_SERVICE_TYPE_CONNECTED_DEVICE);
    else startForeground(1, n);

    tts = new TextToSpeech(this, st -> { if (st == TextToSpeech.SUCCESS) tts.setLanguage(Locale.FRANCE); });
    emettre();
    fil = new HandlerThread("pilulier"); fil.start();
    h = new Handler(fil.getLooper());
    h.post(boucle);
  }

  PendingIntent ouvrirAppli() {
    Intent i = new Intent(this, MainActivity.class).setFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_SINGLE_TOP);
    return PendingIntent.getActivity(this, 0, i, PendingIntent.FLAG_IMMUTABLE | PendingIntent.FLAG_UPDATE_CURRENT);
  }

  // ---- signal Bluetooth ----
  final AdvertiseCallback retourEmission = new RetourEmission();
  static class RetourEmission extends AdvertiseCallback {
    @Override public void onStartSuccess(AdvertiseSettings s) { etat = "actif"; }
    @Override public void onStartFailure(int code) { etat = code == ADVERTISE_FAILED_ALREADY_STARTED ? "actif" : "Bluetooth en erreur (" + code + ")"; }
  }

  void emettre() {
    try {
      BluetoothManager bm = getSystemService(BluetoothManager.class);
      BluetoothAdapter ad = bm == null ? null : bm.getAdapter();
      if (ad == null) { etat = "pas de Bluetooth"; return; }
      if (!ad.isEnabled()) { etat = "Bluetooth éteint"; return; }
      emetteur = ad.getBluetoothLeAdvertiser();
      if (emetteur == null) { etat = "Bluetooth non compatible"; return; }
      AdvertiseSettings s = new AdvertiseSettings.Builder()
          .setAdvertiseMode(AdvertiseSettings.ADVERTISE_MODE_LOW_POWER)
          .setTxPowerLevel(AdvertiseSettings.ADVERTISE_TX_POWER_MEDIUM)
          .setConnectable(false).setTimeout(0).build();
      AdvertiseData d = new AdvertiseData.Builder()
          .addServiceUuid(new ParcelUuid(UUID_TEL)).setIncludeDeviceName(false).build();
      emetteur.startAdvertising(s, d, retourEmission);
    } catch (SecurityException e) { etat = "autorisation Bluetooth refusée"; }
    catch (Exception e) { etat = "Bluetooth en erreur"; }
  }

  // ---- surveillance du pilulier ----
  final Runnable boucle = new Boucle();
  // ---- alarme sur le téléphone : la phrase se répète jusqu'à « J'ai pris » ou « Silence » ----
  static volatile String silenceCle = "";     // alarme rendue muette sur le téléphone
  String cleAlarme = "";                      // alarme en cours (nom de la case)
  long derniereParole = 0;
  String phraseEnCours = "";

  class Boucle implements Runnable {
    @Override public void run() {
      if (!"actif".equals(etat)) emettre();      // Bluetooth rallumé entre-temps ?
      String r = Outils.http("GET", Outils.base(PresenceService.this) + "/api/etat", null);
      if (!r.equals("ERR")) {
        try {
          JSONObject j = new JSONObject(r);
          int rel = j.optInt("relance", 0);
          String e = j.optString("etat", "");
          String nom = j.optString("alerteNom", "");
          boolean enAlarme = e.equals("alerte") || e.equals("oubli");
          if (!enAlarme) {
            if (!cleAlarme.isEmpty()) getSystemService(NotificationManager.class).cancel(2);
            cleAlarme = ""; phraseEnCours = "";
          } else {
            boolean relance = derniereRelance >= 0 && rel > derniereRelance;
            if (!nom.equals(cleAlarme) || relance) {          // nouvelle alarme, ou retour à la maison
              cleAlarme = nom;
              if (relance) silenceCle = "";
              phraseEnCours = relance ? "Tu viens d'arriver, il faut que tu prennes ton médicament."
                                      : "C'est l'heure de prendre ton médicament.";
              notifier(relance ? "Tu viens d'arriver !" : "C'est l'heure !", "Prends ton médicament : " + nom);
              derniereParole = 0;
            }
            long maint = System.currentTimeMillis();
            if (!cleAlarme.equals(silenceCle) && maint - derniereParole >= 29000) {   // toutes les 30 s
              derniereParole = maint;
              parler(phraseEnCours);
            }
          }
          derniereRelance = rel;
          dernierEtat = e;
        } catch (Exception ex) {}
      }
      h.postDelayed(this, cleAlarme.isEmpty() ? 30000 : 10000);   // plus souvent pendant une alarme
    }
  }

  void parler(String phrase) {
    if (tts == null) return;
    tts.setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_ALARM)
        .setContentType(AudioAttributes.CONTENT_TYPE_SPEECH).build());
    tts.speak(phrase, TextToSpeech.QUEUE_FLUSH, null, "a");
  }

  PendingIntent action(String a, int code) {
    Intent i = new Intent(this, PresenceService.class).setAction(a);
    return PendingIntent.getService(this, code, i, PendingIntent.FLAG_IMMUTABLE | PendingIntent.FLAG_UPDATE_CURRENT);
  }

  void notifier(String titre, String texte) {
    Notification n = new Notification.Builder(this, CANAL_ALERTE)
        .setSmallIcon(android.R.drawable.ic_popup_reminder)
        .setContentTitle(titre).setContentText(texte)
        .setStyle(new Notification.BigTextStyle().bigText(texte))
        .setCategory(Notification.CATEGORY_ALARM)
        .setOngoing(true)
        .addAction(new Notification.Action.Builder(null, "✔ J'ai pris", action("PRIS", 10)).build())
        .addAction(new Notification.Action.Builder(null, "🔇 Silence", action("SILENCE", 11)).build())
        .setContentIntent(ouvrirAppli()).build();
    try { getSystemService(NotificationManager.class).notify(2, n); } catch (SecurityException e) {}
  }

  void arreterParole() {
    silenceCle = cleAlarme;
    if (tts != null) tts.stop();
  }

  @Override public int onStartCommand(Intent i, int f, int id) {
    String a = i == null ? null : i.getAction();
    if ("SILENCE".equals(a)) arreterParole();
    else if ("PRIS".equals(a)) {
      arreterParole();
      getSystemService(NotificationManager.class).cancel(2);
      new Thread(() -> Outils.http("POST", Outils.base(this) + "/api/pris", "x=1")).start();
    }
    return START_STICKY;
  }

  @Override public IBinder onBind(Intent i) { return null; }
  @Override public void onDestroy() {
    try { if (emetteur != null) emetteur.stopAdvertising(retourEmission); } catch (Exception e) {}
    if (h != null) h.removeCallbacksAndMessages(null);
    if (fil != null) fil.quitSafely();
    if (tts != null) tts.shutdown();
    etat = "arrêté";
    super.onDestroy();
  }
}
