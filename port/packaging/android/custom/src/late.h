/* ---- Frames that begin as late as they may while the GPU is behind ----
 * When the GPU cannot keep up with the frame rate limit, frames wait in line for it: the game begins the next as soon as it can, and
 * by the time it is drawn, what the player did for it is old. So each is begun only so early that the GPU gets it just before it
 * runs out of work. Nothing is held while the game, the drawing or the limit sets the pace. Times are in ns; no calls out of here,
 * so that it can be tried against a made-up device (tests/late). The game's thread begins frames, another draws them, a third hands
 * them to the GPU, each in turn; whoever comes here holds g_late.lock. */
#define LATE_LINE 4 /* frames that are kept track of */
static struct {
    volatile u8 lock;
    u32 begins, count;          /* how many frames were begun, and handed to the GPU */
    long begun[LATE_LINE];      /* when the last ones were begun; odd: later than they could have been */
    struct { void *fence; long begun, waited; } drawn[LATE_LINE]; int drawing; /* those being drawn, or on their way from there; when each was begun, and how long it has waited for the GPU */
    long latest;                /* when the last that got as far was begun */
    void *fence[LATE_LINE]; long handed[LATE_LINE], done[LATE_LINE]; /* the last the GPU was given, and when it is through with each, as far as is known */
    void *passed;               /* the last fence that was waited for: nobody may look at it any more */
    float gpu, pace, work;      /* ms: the GPU's time for a frame, from one frame to the next, and from a frame's beginning until it is handed over */
    float spare;                /* how long before the GPU runs out it is to have the next (ms) */
} g_late = { .spare = 1.5f };
static void late_reset(void)
{
    g_late.begins = g_late.count = 0; g_late.drawing = 0; g_late.latest = 0; g_late.gpu = g_late.pace = g_late.work = 0.0f;
}
/* A frame is being drawn; it had to wait for the GPU to be through with the last that had its fence, from `from` to `to`. */
static void late_waited(void *fence, long from, long to)
{
    const u32 n = g_late.count;
    g_late.passed = fence;
    if (g_late.drawing == LATE_LINE) g_late.drawing = 0; /* they never came */
    /* Which one: the last that was begun before. The next begins only once this one is being drawn, so that may be just now. */
    long begun = 0;
    for (u32 i = 0; i < LATE_LINE && i < g_late.begins; i++) {
        begun = g_late.begun[(g_late.begins - 1 - i) % LATE_LINE];
        if (begun < from - 400000L) break;
        begun = 0;
    }
    if (begun) g_late.latest = begun;
    g_late.drawn[g_late.drawing].fence = fence; g_late.drawn[g_late.drawing].begun = begun; g_late.drawn[g_late.drawing++].waited = to - from;
    if (to - from < 150000L) return; /* the GPU was already */
    for (u32 i = n, least = n > LATE_LINE ? n - LATE_LINE : 0; i-- > least;) { /* the newest with that fence: they are used again */
        if (g_late.fence[i % LATE_LINE] != fence) continue;
        g_late.done[i % LATE_LINE] = to;
        for (u32 k = i + 1; k < n; k++) { /* and those after it follow */
            const long before = g_late.done[(k - 1) % LATE_LINE], at = g_late.handed[k % LATE_LINE];
            g_late.done[k % LATE_LINE] = (at > before ? at : before) + (long)(g_late.gpu * 1e6f);
        }
        return;
    }
}
static void *late_last(void) { return g_late.count ? g_late.fence[(g_late.count - 1) % LATE_LINE] : 0; }
/* A frame goes to the GPU. `idle`: it was through with the one before; `gpu`: how long the last that is known of took it, in ms. */
static void late_handed(void *fence, long time, int idle, float gpu)
{
    const u32 n = g_late.count;
    long begun = 0, waited = 0;
    for (int i = 0; i < g_late.drawing; i++) {
        if (g_late.drawn[i].fence != fence) continue;
        begun = g_late.drawn[i].begun; waited = g_late.drawn[i].waited;
        for (int k = i + 1; k < g_late.drawing; k++) g_late.drawn[k - i - 1] = g_late.drawn[k];
        g_late.drawing -= i + 1;
        break;
    }
    if (!(gpu > 0.2f && gpu < 200.0f)) { late_reset(); return; }
    if (n) {
        const float took = (float)(time - g_late.handed[(n - 1) % LATE_LINE]) * 1e-6f;
        if (took > 250.0f || took < 0.0f) { late_reset(); return; } /* loading, or away */
        if (!(g_late.pace > 0.0f)) g_late.pace = took;
        g_late.pace += ((took > 2.0f * g_late.pace ? 2.0f * g_late.pace : took) - g_late.pace) * 0.08f;
    }
    if (!(g_late.gpu > 0.0f)) g_late.gpu = gpu;
    /* By its own clock a frame may take longer than there is from one to the next: two can be worked on at once. */
    g_late.gpu += ((g_late.pace > 0.0f && gpu > g_late.pace ? g_late.pace : gpu) - g_late.gpu) * 0.15f;
    long before = n ? g_late.done[(n - 1) % LATE_LINE] : 0;
    if (n > 1) {
        if (idle) { if (before > time) before = time; }
        else if (before < time) before = time; /* it took longer than usual, and goes on */
        /* The GPU without work costs frames: at once a good deal earlier, and only slowly later again. */
        if (!idle) g_late.spare -= 0.0015f;
        else if (begun & 1) g_late.spare += 0.4f;
        const float most = g_late.gpu > 14.0f ? 14.0f : g_late.gpu;
        g_late.spare = g_late.spare < 0.5f ? 0.5f : g_late.spare > most ? most : g_late.spare;
    }
    if (begun) {
        const float work = (float)(time - begun - waited) * 1e-6f;
        if (work > 0.0f && work < 100.0f) g_late.work = g_late.work > 0.0f ? g_late.work + (work - g_late.work) * 0.1f : work;
    }
    g_late.fence[n % LATE_LINE] = fence;
    g_late.handed[n % LATE_LINE] = time;
    g_late.done[n % LATE_LINE] = (before > time ? before : time) + (long)(g_late.gpu * 1e6f);
    g_late.count = n + 1;
}
/* When the GPU will be through with a frame that was begun then, and comes after what keeps it busy until `free_`. */
static long late_after(long begun, long free_)
{
    const long then = begun + (long)(g_late.work * 1e6f);
    return (then > free_ ? then : free_) + (long)(g_late.gpu * 1e6f);
}
/* The game could begin a frame at `time`: when it should. */
static long late_begin(long time)
{
    long to = time;
    if (g_late.count > 8 && g_late.work > 0.0f) {
        long free_ = g_late.done[(g_late.count - 1) % LATE_LINE];
        for (int i = 0; i < g_late.drawing; i++) free_ = late_after(g_late.drawn[i].begun, free_);
        if (g_late.begins) { /* the last may be just about to be drawn */
            const long last = g_late.begun[(g_late.begins - 1) % LATE_LINE];
            if (last > g_late.latest) free_ = late_after(last, free_);
        }
        const long want = free_ - (long)((g_late.work + g_late.spare) * 1e6f), latest = time + (long)(2e6f * g_late.gpu);
        if (want > time) to = want < latest ? want : latest;
    }
    g_late.begun[g_late.begins++ % LATE_LINE] = to > time + 100000L ? to | 1 : to & ~1L;
    return to;
}
