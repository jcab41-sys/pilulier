package fr.jc.pilulier;

import android.content.Context;
import android.content.SharedPreferences;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;

class Outils {
  static SharedPreferences prefs(Context c) { return c.getSharedPreferences("pilulier", Context.MODE_PRIVATE); }

  static String base(Context c) {
    String ip = prefs(c).getString("ip", "");
    if (ip.isEmpty()) ip = "pilulier.local";
    return ip.startsWith("http") ? ip : "http://" + ip;
  }

  /** Renvoie la réponse, ou "ERR" si le pilulier ne répond pas. */
  static String http(String methode, String url, String corps) { return http(methode, url, corps, 3000, 8000); }

  static {
    // Le petit serveur du pilulier ferme la connexion après chaque réponse :
    // ne jamais réutiliser une ancienne connexion (sinon une demande sur deux échoue).
    System.setProperty("http.keepAlive", "false");
  }

  static String http(String methode, String url, String corps, int tCo, int tLu) {
    String r = http1(methode, url, corps, tCo, tLu);
    if (r.equals("ERR") && url.contains("/api/etat")) {        // 2e essai, une demi-seconde après
      try { Thread.sleep(500); } catch (InterruptedException e) {}
      r = http1(methode, url, corps, tCo, tLu);
    }
    return r;
  }

  static String http1(String methode, String url, String corps, int tCo, int tLu) {
    HttpURLConnection c = null;
    try {
      c = (HttpURLConnection) new URL(url).openConnection();
      c.setConnectTimeout(tCo);
      c.setReadTimeout(tLu);
      c.setRequestMethod(methode);
      c.setUseCaches(false);
      c.setRequestProperty("Connection", "close");
      if (corps != null) {
        c.setDoOutput(true);
        c.setRequestProperty("Content-Type", "application/x-www-form-urlencoded; charset=utf-8");
        OutputStream o = c.getOutputStream(); o.write(corps.getBytes("UTF-8")); o.close();
      }
      if (c.getResponseCode() == 503) return "OCCUPE";        // le carrousel tourne
      InputStream in = c.getInputStream();
      ByteArrayOutputStream b = new ByteArrayOutputStream();
      byte[] t = new byte[4096]; int n;
      while ((n = in.read(t)) > 0) b.write(t, 0, n);
      return b.toString("UTF-8");
    } catch (Exception e) {
      return "ERR";
    } finally { if (c != null) c.disconnect(); }
  }
}
