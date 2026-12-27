package io.github.summers_aaron.halo3;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Context;
import android.content.DialogInterface;
import android.content.SharedPreferences;
import android.content.pm.PackageInfo;
import android.util.Log;

/** What this version brought: once in the main menu after an update, and whenever Y is pressed in the game's Settings. */
final class News {
    private static final String[] WHAT = {
        "CUSTOM 1 and CUSTOM 2: make your own button layouts, with separate buttons on foot and in vehicles. They are under Game Controls, Button Layout.",
        "An action can have two buttons, and back buttons work if your controller sends them.",
        "Less delay between your controller and the screen while the game runs below its frame rate limit.",
        "16 guns have a rumble of their own.",
        "While you aim down the sights, aim assist and the red reticle reach 30% farther, as your bullets do.",
        "Going back to the menus from a campaign level no longer fades slowly to black.",
        "LB and RB switch tabs in the Start menu.",
    };
    private static AlertDialog open;
    private static volatile boolean waiting; // it is still to come by itself, or is on the screen
    static boolean waiting() { return waiting; }
    static String text() {
        StringBuilder all = new StringBuilder();
        for (String s : WHAT) all.append("\u2022 ").append(s).append("\n\n");
        return all.append("To see this again, press Y in Settings.").toString();
    }
    /** Whether to show it unasked: this version was not here before, and an earlier one was. */
    static boolean due(String version, String seen, long installed, long updated) { return !version.equals(seen) && (seen != null || updated != installed); }

    static void start(final Activity a) {
        try {
            final PackageInfo here = a.getPackageManager().getPackageInfo(a.getPackageName(), 0);
            final SharedPreferences kept = a.getSharedPreferences("whatsnew", Context.MODE_PRIVATE);
            final boolean due = due(here.versionName, kept.getString("seen", null), here.firstInstallTime, here.lastUpdateTime);
            if (!due) { kept.edit().putString("seen", here.versionName).apply(); return; }
            waiting = true;
            Thread t = new Thread("Halo3WhatsNew") {
                @Override public void run() {
                    try { for (int there = 0; there < 5; there = Tuning.menu() ? there + 1 : 0) sleep(250); } // the main menu, settled
                    catch (InterruptedException e) { waiting = false; return; }
                    a.runOnUiThread(new Runnable() {
                        @Override public void run() { if (show(a)) kept.edit().putString("seen", here.versionName).apply(); else waiting = false; }
                    });
                }
            };
            t.setDaemon(true);
            t.start();
        } catch (Exception e) { waiting = false; Log.w("Halo3Tuning", "What is new will not show by itself", e); }
    }
    static boolean show(Activity a) {
        try {
            if (a.isFinishing() || a.isDestroyed() || open != null && open.isShowing()) return false;
            String version = a.getPackageManager().getPackageInfo(a.getPackageName(), 0).versionName;
            open = new AlertDialog.Builder(a, android.R.style.Theme_Material_Dialog_Alert).setTitle("What's new in v" + version).setMessage(text()).setPositiveButton("OK (A)", null).create();
            open.setOnDismissListener(new DialogInterface.OnDismissListener() { @Override public void onDismiss(DialogInterface d) { waiting = false; } });
            Tuning.drive(open, null, 700, DialogInterface.BUTTON_POSITIVE);
            return true;
        } catch (Exception e) { Log.w("Halo3Tuning", "Could not show what is new", e); return false; }
    }
}
