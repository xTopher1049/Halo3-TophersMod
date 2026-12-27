package io.github.summers_aaron.halo3;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Context;
import android.content.DialogInterface;
import android.content.SharedPreferences;
import android.hardware.Sensor;
import android.hardware.SensorEvent;
import android.hardware.SensorEventListener;
import android.hardware.SensorManager;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;
import android.view.View;
import android.widget.Button;
import java.util.Locale;

/** The gyroscope's zero point: what it says while the device lies still, which would otherwise turn the aim all the time. */
final class Zero {
    /** Taken off every reading, in radians a second around the device's own sides. */
    private static volatile float[] off = new float[3];
    static float[] off() { return off; }

    private static SharedPreferences kept(Context c) { return c.getSharedPreferences("gyro", Context.MODE_PRIVATE); }
    /** What was found before, if it was with this gyroscope. */
    static void load(Context c, Sensor gyroscope) {
        SharedPreferences p = kept(c);
        if (gyroscope.getName().equals(p.getString("name", null))) off = new float[] {p.getFloat("x", 0), p.getFloat("y", 0), p.getFloat("z", 0)};
    }

    /** Looks for a time in which the device lies still. A fan or a speaker may shake it, but over half a second that comes to nothing; a hand never holds it so. */
    static final class Search {
        static final int NEEDED = 8; // parts of half a second, one after the other
        private static final long PART = 500000000L;
        private static final float SHAKE = 0.05f, APART = 0.006f, MOST = 0.2f; // radians a second
        private final double[] sum = new double[3], squares = new double[3], all = new double[3];
        private long from;
        private int count, still;
        /** How much of it is there, up to NEEDED. */
        int add(long time, float x, float y, float z) {
            if (from == 0) from = time;
            if (still == NEEDED) return still;
            float[] v = {x, y, z};
            for (int i = 0; i < 3; i++) { sum[i] += v[i]; squares[i] += (double)v[i] * v[i]; }
            count++;
            if (time - from < PART) return still;
            boolean steady = count >= 10 && time - from < 2 * PART, same = steady;
            for (int i = 0; i < 3; i++) {
                double mean = sum[i] / count;
                if (Math.sqrt(Math.max(0, squares[i] / count - mean * mean)) > SHAKE || Math.abs(mean) > MOST) steady = false;
                if (still > 0 && Math.abs(mean - all[i] / still) > APART) same = false;
            }
            if (!steady || !same) { still = 0; all[0] = all[1] = all[2] = 0; } // from the start again
            if (steady) { for (int i = 0; i < 3; i++) all[i] += sum[i] / count; still++; }
            for (int i = 0; i < 3; i++) sum[i] = squares[i] = 0;
            count = 0;
            from = time;
            return still;
        }
        float[] found() { return new float[] {(float)(all[0] / NEEDED), (float)(all[1] / NEEDED), (float)(all[2] / NEEDED)}; }
    }

    private static final String FIRST = "Put your device down on a flat, stable surface, such as a table. It can't move while the zero point is being found.\n\nThen press A to continue, and let go of it.";
    private static final int SETTLE = 1000, GIVE_UP = 20000; // ms: after the press, and in all
    private static AlertDialog open;
    /** After Calibrate Zero Point in the game's settings. */
    static void ask(Activity a) {
        try {
            if (a.isFinishing() || a.isDestroyed() || open != null && open.isShowing()) return;
            new Zero(a).show();
        } catch (RuntimeException e) { Log.w("Halo3Tuning", "Could not calibrate", e); }
    }

    private final Activity activity;
    private final SensorManager sensors;
    private final Sensor gyroscope;
    private final Handler main = new Handler(Looper.getMainLooper());
    private AlertDialog dialog;
    private SensorEventListener listener;
    private Zero(Activity a) {
        activity = a;
        sensors = (SensorManager)a.getSystemService(Context.SENSOR_SERVICE);
        gyroscope = sensors == null ? null : sensors.getDefaultSensor(Sensor.TYPE_GYROSCOPE);
    }
    private void show() {
        boolean can = gyroscope != null;
        AlertDialog.Builder b = new AlertDialog.Builder(activity, android.R.style.Theme_Material_Dialog_Alert).setTitle("Calibrate zero point")
                .setMessage(can ? FIRST : "This device has no gyroscope, so there is nothing to calibrate.")
                .setPositiveButton(can ? "Continue (A)" : "OK", null);
        if (can) b.setNegativeButton("Cancel (B)", null);
        open = dialog = b.create();
        dialog.setOnDismissListener(new DialogInterface.OnDismissListener() { @Override public void onDismiss(DialogInterface d) { stop(); } });
        if (can) Tuning.drive(dialog, null, 700, DialogInterface.BUTTON_NEGATIVE, DialogInterface.BUTTON_POSITIVE);
        else Tuning.drive(dialog, null, 700, DialogInterface.BUTTON_POSITIVE);
        if (can) then(DialogInterface.BUTTON_POSITIVE, new Runnable() { @Override public void run() { search(); } });
    }
    /** What a button does, instead of closing the dialog. */
    private void then(int which, final Runnable what) {
        dialog.getButton(which).setOnClickListener(new View.OnClickListener() { @Override public void onClick(View v) { what.run(); } });
    }
    private void buttons(boolean there) {
        for (int which : new int[] {DialogInterface.BUTTON_NEGATIVE, DialogInterface.BUTTON_POSITIVE}) dialog.getButton(which).setVisibility(there ? View.VISIBLE : View.INVISIBLE);
    }
    private void stop() {
        main.removeCallbacksAndMessages(null);
        if (listener != null) sensors.unregisterListener(listener);
        listener = null;
    }
    private void search() {
        stop();
        buttons(false); // so that a stray press does not end it; B still does
        dialog.setMessage("Don't touch the device...");
        main.postDelayed(new Runnable() {
            @Override public void run() {
                final Search s = new Search();
                listener = new SensorEventListener() {
                    private int was = -1;
                    @Override public void onSensorChanged(SensorEvent e) {
                        if (listener != this) return;
                        int have = s.add(e.timestamp, e.values[0], e.values[1], e.values[2]);
                        if (have == Search.NEEDED) { done(s.found()); return; }
                        if (have != was) dialog.setMessage((have < was ? "It moved, so this starts again. " : "") + "Don't touch the device... " + (Search.NEEDED - have + 1) / 2);
                        was = have;
                    }
                    @Override public void onAccuracyChanged(Sensor s, int accuracy) {}
                };
                if (!sensors.registerListener(listener, gyroscope, 5000, main)) failed();
            }
        }, SETTLE);
        main.postDelayed(new Runnable() { @Override public void run() { failed(); } }, SETTLE + GIVE_UP);
    }
    private void failed() {
        stop();
        end("The device kept moving, so nothing was changed. Put it on something steadier and try again.", "Try again (A)", new Runnable() { @Override public void run() { search(); } });
    }
    private void done(float[] found) {
        stop();
        off = found;
        kept(activity).edit().putString("name", gyroscope.getName()).putFloat("x", found[0]).putFloat("y", found[1]).putFloat("z", found[2]).apply();
        double drift = Math.toDegrees(Math.sqrt(found[0] * found[0] + found[1] * found[1] + found[2] * found[2]));
        Log.i("Halo3Tuning", "The gyroscope's zero point: " + java.util.Arrays.toString(found));
        end(String.format(Locale.ROOT, "Done. Your gyro was drifting by %.2f degrees a second, and that is now taken out.\n\nYou can pick your device up again.", drift), "OK (A)", new Runnable() { @Override public void run() { dialog.dismiss(); } });
        dialog.getButton(DialogInterface.BUTTON_NEGATIVE).setVisibility(View.INVISIBLE);
    }
    private void end(String message, String button, Runnable what) {
        dialog.setMessage(message);
        buttons(true);
        Button b = dialog.getButton(DialogInterface.BUTTON_POSITIVE);
        b.setText(button);
        then(DialogInterface.BUTTON_POSITIVE, what);
        b.requestFocus();
    }
}
