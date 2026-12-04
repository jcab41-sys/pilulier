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

  static String http(String methode, String url, String corps, int tCo, int tLu) {
    HttpURLConnection c = null;
    try {
      c = (HttpURLConnection) new URL(url).openConnection();
      c.setConnectTimeout(tCo);
      c.setReadTimeout(tLu);
      c.setRequestMethod(methode);
      if (corps != null) {
        c.setDoOutput(true);
        c.setRequestProperty("Content-Type", "application/x-www-form-urlencoded; charset=utf-8");
        OutputStream o = c.getOutputStream(); o.write(corps.getBytes("UTF-8")); o.close();
      }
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
