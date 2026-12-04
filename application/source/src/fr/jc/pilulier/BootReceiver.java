package fr.jc.pilulier;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;

public class BootReceiver extends BroadcastReceiver {
  @Override public void onReceive(Context c, Intent i) {
    if (Outils.prefs(c).getBoolean("presence", true)) PresenceService.demarrer(c);
  }
}
