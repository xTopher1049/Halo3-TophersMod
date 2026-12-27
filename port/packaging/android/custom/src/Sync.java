package io.github.summers_aaron.halo3;

import android.app.Activity;
import android.app.Application;
import android.content.Context;
import android.hardware.display.DisplayManager;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;
import android.view.Choreographer;

/** With VSync on, tells the game when the screen refreshes and how often. Nothing while it is off. */
final class Sync implements Choreographer.FrameCallback, Runnable {
    private static final String TAG = "Halo3Sync";
    static native int follows();
    static native int every();
    /** The time of a refresh and from one to the next, in nanoseconds; a period of 0: not known. */
    static native void beat(long time, long period);
    /** How long before it is seen Android has to have a frame, in nanoseconds; 0: not known. */
    static native void lead(long lead);

    /** Android 13 also says when what is drawn now is to be seen, and by when it has to be done. */
    private static final class Exact implements Choreographer.VsyncCallback {
        private final Sync sync;
        Exact(Sync s) { sync = s; }
        @Override public void onVsync(Choreographer.FrameData d) {
            Choreographer.FrameTimeline t = d.getPreferredFrameTimeline();
            long seen = t.getExpectedPresentationTimeNanos(), by = t.getDeadlineNanos();
            boolean sane = seen > by && seen - by < 40000000L;
            lead(sane ? seen - by : 0);
            sync.tick(d.getFrameTimeNanos(), sane ? seen : d.getFrameTimeNanos());
        }
        void next() { Choreographer.getInstance().postVsyncCallback(this); }
    }
    private Object exact; // an Exact, where there is one
    private void next() {
        if (exact != null) ((Exact)exact).next(); else Choreographer.getInstance().postFrameCallback(this);
    }

    /** The fastest of the screen's rates that frames at this limit go into evenly, such as 60 on a screen with 60 and 90; else the fastest. */
    static int best(float[] rates, int limit) {
        int best = -1;
        boolean even = false;
        for (int i = 0; i < rates.length; i++) {
            float times = limit > 0 ? rates[i] / limit : 0;
            boolean fits = limit > 0 && times > 0.97f && Math.abs(times - Math.round(times)) < 0.03f * times;
            if (best < 0 || fits && !even || fits == even && rates[i] > rates[best]) { best = i; even = fits; }
        }
        return best;
    }
    /** Called by Halo3GameActivity as it comes to the front, and when the limit or the screen changes. */
    static void ask(Activity a, int limit) {
        android.view.Display d = a.getWindowManager().getDefaultDisplay();
        if (d == null) return;
        android.view.Display.Mode now = d.getMode();
        java.util.ArrayList<android.view.Display.Mode> same = new java.util.ArrayList<>();
        for (android.view.Display.Mode m : d.getSupportedModes())
            if (m.getPhysicalWidth() == now.getPhysicalWidth() && m.getPhysicalHeight() == now.getPhysicalHeight()) same.add(m);
        float[] rates = new float[same.size()];
        for (int i = 0; i < rates.length; i++) rates[i] = same.get(i).getRefreshRate();
        int at = best(rates, limit);
        android.view.Display.Mode m = at < 0 ? now : same.get(at);
        android.view.WindowManager.LayoutParams p = a.getWindow().getAttributes();
        p.preferredDisplayModeId = m.getModeId();
        p.preferredRefreshRate = m.getRefreshRate();
        a.getWindow().setAttributes(p);
        Log.i(TAG, "Of " + java.util.Arrays.toString(rates) + " for a limit of " + limit + ": " + m.getRefreshRate());
    }

    private static Sync only;
    private final Activity activity;
    private final Handler main = new Handler(Looper.getMainLooper());
    private boolean front, on;
    private long said, period; // what Android says is between two refreshes, and what it is
    private final long[] steps = new long[SEEN];
    private int seen;
    private long last;

    static void start(Activity a) {
        try { if (only == null) only = new Sync(a); } catch (RuntimeException e) { Log.w(TAG, "VSync goes by the game's own clock", e); }
    }
    private Sync(Activity a) {
        activity = a;
        try { if (android.os.Build.VERSION.SDK_INT >= 33) exact = new Exact(this); } catch (LinkageError e) { Log.w(TAG, "The older way it is", e); }
        a.getApplication().registerActivityLifecycleCallbacks(new Application.ActivityLifecycleCallbacks() {
            @Override public void onActivityResumed(Activity b) { if (b == activity) { front = true; main.removeCallbacks(Sync.this); run(); } }
            @Override public void onActivityPaused(Activity b) { if (b == activity) stop(); }
            @Override public void onActivityDestroyed(Activity b) { if (b == activity) stop(); }
            @Override public void onActivityCreated(Activity b, Bundle s) {}
            @Override public void onActivityStarted(Activity b) {}
            @Override public void onActivityStopped(Activity b) {}
            @Override public void onActivitySaveInstanceState(Activity b, Bundle s) {}
        });
        ((DisplayManager)a.getSystemService(Context.DISPLAY_SERVICE)).registerDisplayListener(new DisplayManager.DisplayListener() {
            @Override public void onDisplayChanged(int id) { if (front) look(); }
            @Override public void onDisplayAdded(int id) {}
            @Override public void onDisplayRemoved(int id) {}
        }, main);
        front = true; // the game's window is on its way
        main.post(this);
    }
    private void stop() {
        front = false;
        main.removeCallbacks(this);
        beat(0, 0);
    }
    /** Twice a second: is VSync on? */
    @Override public void run() {
        if (!front) return;
        main.postDelayed(this, 500);
        look();
    }
    /** And whenever Android says that the screen has changed: how often does it refresh? */
    private void look() {
        try {
            if (follows() == 0) { if (said != 0) { said = period = 0; beat(0, 0); } return; }
            float rate = activity.getWindowManager().getDefaultDisplay().getMode().getRefreshRate();
            long now = rate >= 24 && rate <= 400 ? (long)(1e9 / rate) : 0;
            if (now != said) {
                Log.i(TAG, "The screen refreshes " + rate + " times a second");
                said = period = now;
                seen = 0;
                last = 0;
                beat(0, 0);
            }
            if (period != 0 && !on) { on = true; next(); }
        } catch (RuntimeException e) { Log.w(TAG, "No word of the screen", e); said = period = 0; beat(0, 0); }
    }
    @Override public void doFrame(long time) { tick(time, time); }
    /** The screen's beat came at `time`; `shown` is when it refreshes, if that is known, or the same. */
    private void tick(long time, long shown) {
        if (!front || period == 0) { on = false; last = 0; return; }
        if (last != 0 && time > last && time - last < 200000000L) {
            steps[seen++] = time - last;
            if (seen == SEEN) {
                long is = real(steps, said);
                if (is != period) { Log.i(TAG, "It says " + said + " ns, but refreshes every " + is); period = is; }
                seen = 0;
            }
        }
        last = time;
        beat(shown, period);
        next();
    }

    private static final int SEEN = 60;
    /** From one refresh to the next, by when they came: what Android says, unless they do not come in steps of that. */
    static long real(long[] steps, long said) {
        if (off(steps, said) < 0.1) return said;
        long[] sorted = steps.clone();
        java.util.Arrays.sort(sorted);
        long usual = sorted[sorted.length / 2];
        return usual > 2500000 && usual < 45000000 && off(steps, usual) < 0.1 ? usual : said;
    }
    /** How far they are from whole numbers of it, on average, in parts of it. */
    private static double off(long[] steps, long period) {
        double sum = 0;
        for (long s : steps) { double n = (double)s / period; sum += Math.abs(n - Math.max(1, Math.round(n))); }
        return sum / steps.length;
    }
}
