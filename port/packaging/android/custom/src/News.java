package io.github.summers_aaron.halo3;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Context;
import android.content.DialogInterface;
import android.content.SharedPreferences;
import android.content.pm.PackageInfo;
import android.util.Log;

/** What this version brought: once in the main menu after an update, and whenever X is pressed in the game's Settings. */
final class News {
    private static final String[] WHAT = {
        "The Guide, without an Xbox button: press Y in the main menu, in a lobby, or in the menu during a game, for profiles, friends, lobby codes and SlopBox Live.",
        "Profiles in the Guide opens on all four players, so you can see which controller is which player, and choose a profile for each.",
        "Change Name, in the Guide under Profiles: the name other players see. Your saves and progress stay as they are.",
        "The game starts with the profile you used last, not always with Player 1.",
        "Pulling down the notifications in a multiplayer game no longer freezes it for everyone.",
        "Split screen: aiming down sights and sprinting change only the view of the player who does it, and Player 2 has the Realistic flashlight too.",
        "Start and Resume Solo Game are for whoever presses A, even with other profiles signed in. For co-op, go to Campaign.",
        "Rumble for each player's own controller, over Bluetooth too where Android has it for that controller. While Player 1 plays on such a controller, the device itself stays still.",
    };
    private static AlertDialog open;
    private static volatile boolean waiting; // it is still to come by itself, or is on the screen
    static boolean waiting() { return waiting; }
    static String text() {
        StringBuilder all = new StringBuilder();
        for (String s : WHAT) all.append("\u2022 ").append(s).append("\n\n");
        return all.append("To see this again, press X in Settings.").toString();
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
