package io.github.summers_aaron.halo3;

import android.app.Activity;
import android.app.Application;
import android.os.*;
import android.util.Log;
import android.view.InputDevice;

/** The motors of controllers that Android itself can shake, as many Bluetooth ones: each player's own. Only while the game is in front. */
final class Pads {
    private static final String TAG = "Halo3Pads";
    /** Android's number for the controller in this place, 0 to 3; 0: none, or one that UsbPad has. */
    static native int seated(int seat);
    /** What its motors are to do now, strong | weak << 8, 0 to 255 each. */
    static native int stir(int seat);
    /** Which places have a controller with motors, a bit each, and which of those are not built into this device. */
    static native void moved(int seats, int apart);

    private static final int SEATS = 4, STRONG = 0;
    private static final long LASTS = 600, RENEW = 450, APART = 40; // ms. Should we ever fail to stop it, it ends by itself.
    private static Pads only;

    static void start(Activity a) {
        if (only != null) return;
        try { only = new Pads(a); } catch (RuntimeException e) { Log.w(TAG, "No controller vibration", e); }
    }

    /** One controller; both motors by themselves from Android 12 on, before that one for both. */
    private static final class Pad {
        final int id;
        private VibratorManager both;
        private Vibrator one;
        private int[] motors = {};
        private boolean apart;
        private int last;
        private long when;

        Pad(int id) {
            this.id = id;
            InputDevice d = InputDevice.getDevice(id);
            if (d == null) return;
            if (Build.VERSION.SDK_INT >= 29) try { apart = (Boolean)InputDevice.class.getMethod("isExternal").invoke(d); } catch (ReflectiveOperationException e) { apart = false; }
            if (Build.VERSION.SDK_INT >= 31) try {
                both = (VibratorManager)InputDevice.class.getMethod("getVibratorManager").invoke(d);
                motors = both.getVibratorIds();
            } catch (ReflectiveOperationException e) { both = null; }
            if (motors.length < 2) { both = null; one = d.getVibrator(); if (one != null && !one.hasVibrator()) one = null; }
            Log.i(TAG, d.getName() + ": " + (apart ? "" : "built in, ") + (both != null ? motors.length + " motors" : one != null ? "a motor" : "Android has no vibration for it"));
        }
        boolean moves() { return both != null || one != null; }
        void go(int to, long time) {
            if (to == 0 && last == 0) return;
            boolean more = Math.abs((to & 255) - (last & 255)) > 12 || Math.abs((to >> 8) - (last >> 8)) > 12;
            if (to != 0 && last != 0 && !(time - when >= RENEW || more && time - when >= APART)) return; // every change starts them anew
            last = to;
            when = time;
            if (to == 0) { if (both != null) both.cancel(); else one.cancel(); return; }
            int strong = to & 255, weak = to >> 8;
            if (both == null) { one.vibrate(shot(Math.max(strong, weak))); return; }
            CombinedVibration.ParallelCombination all = CombinedVibration.startParallel();
            if (strong > 0) all.addVibrator(motors[STRONG], shot(strong));
            if (weak > 0) all.addVibrator(motors[STRONG + 1], shot(weak));
            both.vibrate(all.combine());
        }
        private VibrationEffect shot(int hard) { return VibrationEffect.createOneShot(LASTS, hard); }
    }

    private final Activity activity;
    private final Pad[] pads = new Pad[SEATS]; // these are for whoever holds `this`
    private boolean front;
    private int moving = -1;

    private Pads(Activity a) {
        activity = a;
        a.getApplication().registerActivityLifecycleCallbacks(new Application.ActivityLifecycleCallbacks() {
            @Override public void onActivityResumed(Activity b) { if (b == activity) front(true); }
            @Override public void onActivityPaused(Activity b) { if (b == activity) front(false); }
            @Override public void onActivityDestroyed(Activity b) { if (b == activity) front(false); }
            @Override public void onActivityCreated(Activity b, Bundle s) {}
            @Override public void onActivityStarted(Activity b) {}
            @Override public void onActivityStopped(Activity b) {}
            @Override public void onActivitySaveInstanceState(Activity b, Bundle s) {}
        });
        Thread t = new Thread("Halo3Pads") { @Override public void run() { follow(); } };
        t.setDaemon(true);
        t.start();
    }
    private synchronized void front(boolean is) {
        front = is;
        if (!is) for (Pad p : pads) go(p, 0);
        notifyAll();
    }
    private void go(Pad p, int to) {
        if (p == null || !p.moves()) return;
        try { p.go(to, SystemClock.uptimeMillis()); } catch (RuntimeException e) { Log.w(TAG, "The controller did not take it", e); }
    }
    private void follow() {
        try {
            for (;;) {
                int now = 0, away = 0;
                synchronized (this) {
                    while (!front) wait();
                    boolean mine = activity.hasWindowFocus();
                    for (int i = 0; i < SEATS; i++) {
                        int id = seated(i);
                        if (pads[i] != null && pads[i].id != id) { go(pads[i], 0); pads[i] = null; }
                        if (id == 0) continue;
                        if (pads[i] == null) pads[i] = new Pad(id);
                        if (!pads[i].moves()) continue;
                        now |= 1 << i;
                        if (pads[i].apart) away |= 1 << i;
                        go(pads[i], mine ? stir(i) : 0);
                    }
                    if ((now | away << SEATS) != moving) { moving = now | away << SEATS; moved(now, away); }
                }
                Thread.sleep(now == 0 ? 100 : 10);
            }
        } catch (InterruptedException e) { /* nobody does */
        } catch (RuntimeException e) { Log.w(TAG, "Controller vibration stopped working", e); }
    }
}
