/* ---- VSync that keeps to the screen ----
 * With VSync on, the game's frame clock (its "vertical blanks") ticks with the screen's own refresh, once for every so many of
 * them: the fewest that the frame rate limit allows and the device keeps up with. So every frame is on the screen for as long as
 * the next, at 120, 60, 40 or 30 a second on a screen of 120 Hz, and the game's time goes on by just as much. Times are in ns.
 * This part has no calls out of it, so that it can be tried against a made-up screen (tests/sync). */
#define SYNC_LEAST 30           /* frames a second: never held to fewer; the game counts in thirtieths */
#define SYNC_WINDOW 1000000000L /* how long to look at before changing */
#define SYNC_SETTLE 400000000L
#define SYNC_FIRST 3000000000L  /* before trying the faster step again; doubles each time it fails, up to SYNC_LAST */
#define SYNC_LAST 48000000000L
/* On: always even. Auto: even while the game keeps up. */
struct sync_clock { long tick, shift; }; /* the last beat it waited for, and how far its own count is ahead of that */
static struct {
    volatile long period, base; /* the screen: from one refresh to the next, and when one was */
    volatile int every;         /* refreshes for each frame */
    volatile int adapts, free;  /* on Auto it is not held to fewer frames: when it cannot keep up it runs free until it can again */
    volatile float gpu;         /* ms, of the last frame */
    long settings, before, from, retry, since, sum, wait[8]; int frames, usual, clean, short_of; float load; /* sync_frame's */
    struct sync_clock loop, blank; /* the game's main loop, and the clock that frames are shown by */
    long turn;                  /* sync_turn's: when the last frame was to go */
    volatile long lead;         /* how long before a refresh Android has to have a frame; 0: not known (before Android 13) */
    long offset;                /* from a refresh to the loop's beat: it begins as late as it may */
    float gpu_usual, gpu_off, spare; /* the GPU's time, how far it strays, and how long before its time a frame is to be ready (ms) */
    int lates, behind; volatile int skip; /* late one after another; the loop is to leave out a refresh */
    long due;                                           /* sync_due's */
} g_sync = { .every = 1 };
static int sync_fewest(int limit) /* refreshes a frame, by the limit alone */
{
    const float rate = 1e9f / (float)g_sync.period;
    int n = 1;
    while (limit > 0 && rate / (float)n > (float)limit * 1.03f) n++;
    return n;
}
static int sync_most(void) { const int n = (int)(1.03e9f / (float)g_sync.period / (float)SYNC_LEAST); return n < 1 ? 1 : n; }
static int sync_every(int limit)
{
    const int least = sync_fewest(limit), most = sync_most(), n = g_sync.adapts ? 1 : g_sync.every;
    return n < least || most < least ? least : n > most ? most : n;
}
/* Whether the game runs free on Auto: it cannot keep up, or the limit does not go into the screen's rate, which would cost frames. */
static int sync_free(int limit)
{
    if (!g_sync.adapts) return 0;
    const int n = sync_fewest(limit);
    return g_sync.free || (n > 1 && 1e9f / (float)g_sync.period / (float)n < 0.95f * (float)limit);
}
/* The frame rate that the game is to go by. At 30 it takes two of its blanks for each frame, which has to come out even. */
static int sync_rate(int limit)
{
    const int n = sync_every(limit), rate = (int)(1e9f / (float)g_sync.period / (float)n + 0.5f);
    return rate == 30 && (n & 1) ? 31 : rate;
}
static void sync_anew(long time) { g_sync.from = time; g_sync.frames = g_sync.usual = 0; g_sync.sum = 0; g_sync.load = 0.0f; }
/* How long to stay away from a rate that did not work out: longer each time, unless it had lasted a good while. */
static void sync_away(int n, long time)
{
    long *const wait = &g_sync.wait[n < 8 ? n : 7];
    *wait = time - g_sync.since > 20000000000L || !*wait ? SYNC_FIRST : *wait * 2 > SYNC_LAST ? SYNC_LAST : *wait * 2;
    g_sync.retry = time + *wait;
}
static void sync_to(int n, long time) { g_sync.every = n; g_sync.since = time; g_sync.clean = g_sync.short_of = 0; sync_anew(time); }
/* A frame is done: are they coming as they should? */
static void sync_frame(long time, int limit)
{
    const long now = g_sync.period * 8192 + limit * 2 + g_sync.adapts;
    if (now != g_sync.settings) { /* another setting, another screen: what did not work out before says nothing */
        g_sync.settings = now;
        g_sync.free = 0; g_sync.retry = 0; g_sync.short_of = 0;
        for (int i = 0; i < 8; i++) g_sync.wait[i] = 0;
        g_sync.spare = 2.5f;
        sync_to(1, time);
    }
    const int n = sync_every(limit), least = sync_fewest(limit);
    const long took = time - g_sync.before, step = (long)n * g_sync.period;
    g_sync.before = time;
    if (took <= 0 || took > 250000000L) { g_sync.clean = g_sync.short_of = 0; g_sync.since = time; sync_anew(time); return; } /* loading, or just begun */
    if (time - g_sync.since < SYNC_SETTLE) { sync_anew(time); return; } /* frames from before the change are still on their way */
    g_sync.frames++;
    if (took < 4 * step) { g_sync.sum += took; g_sync.usual++; } /* not a hitch, as when something is loaded */
    g_sync.load += g_sync.gpu;
    if (time - g_sync.from < SYNC_WINDOW) return;
    if (g_sync.usual < 10) { sync_anew(time); return; }
    /* A phone always has a frame late now and then; what counts is whether there are as many as there should be. */
    const float pace = (float)g_sync.sum / (float)g_sync.usual / (float)step, load = g_sync.load / (float)g_sync.frames;
    g_sync.short_of = pace > 1.06f ? g_sync.short_of + (pace > 1.25f ? 2 : 1) : 0;
    g_sync.clean = pace < 1.03f ? g_sync.clean + 1 : 0;
    sync_anew(time);
    if (g_sync.adapts) {
        if (!g_sync.free && g_sync.short_of >= 2) { sync_away(0, time); g_sync.free = 1; sync_to(g_sync.every, time); }
        else if (g_sync.free && g_sync.clean >= 2 && time > g_sync.retry) { g_sync.free = 0; sync_to(g_sync.every, time); }
    } else if (g_sync.short_of >= 2) {
        if (n < sync_most()) { sync_away(n, time); sync_to(n + 1, time); }
    } else if (n > least && g_sync.clean >= 2 && time > g_sync.retry) {
        /* The GPU slows itself down when it has little to do, so the time it takes only says that there is room, never that there is none. */
        const float room = (float)(n - 1) * (float)g_sync.period * 1e-6f;
        if (load < 0.92f * room || time > g_sync.retry + 2 * g_sync.wait[n - 1 < 8 ? n - 1 : 7]) sync_to(n - 1, time);
    }
}
/* A frame is drawn: when it is to be handed over. The drawing is a thread of its own, and the time it takes varies; handed over as
 * they come, frames look late or early by as much. So they go a `step` apart, as soon as nearly all of them are ready by then. That
 * moment is looked for all the time: a little earlier while they all have to wait, and later at once when one does not make it.
 * The next may begin only when the last has gone, so an earlier turn also lets go of a frame that waits in line for nothing. */
static long sync_turn(long time, long step)
{
    long turn = g_sync.turn + step;
    if (step <= 0) { g_sync.turn = 0; return time; }
    if (!g_sync.turn || time > turn + step / 2 || turn > time + 2 * step) turn = time;
    const long early = turn - time - 700000L;
    const long earlier = early > 0 ? 6000L + early / 60 : early / 4; /* one slow frame alone hardly counts */
    g_sync.turn = turn - (earlier > 250000L ? 250000L : earlier < -400000L ? -400000L : earlier);
    return turn > time ? turn : time;
}
/* The nearest to `t` of the times that are a number of `step`s from `base`. */
static long sync_near(long t, long base, long step)
{
    long off = (t - base) % step;
    if (off < 0) off += step;
    return t - (off > step / 2 ? off - step : off);
}
/* From one frame to the next; without the screen, by the limit; 0: it does not wait for any. And from one of the game's blanks to the next. */
static long sync_each(int limit, int on)
{
    if (on) return (long)sync_every(limit) * g_sync.period;
    return limit <= 0 || limit >= 500 ? 0 : 1000000000L / limit;
}
static long sync_blanks(int limit, int on) { return sync_each(limit, on) / ((on ? sync_rate(limit) : limit) == 30 ? 2 : 1); }
/* One of the game's two clocks is about to wait until `asked`, and it is `at` now, by its own count (which stands still while the
 * game is away, unlike `time`). When it is to go on, by its own count too: a `step` after the last time. The loop goes on the
 * screen's beat, or without one (`on` is 0) by itself; the blanks, which the game counts, come right between its beats, so that there
 * is always one from each to the next. */
static long sync_until(struct sync_clock *c, long asked, long at, long time, int on, long step, int loop)
{
    const long p = on ? g_sync.period : 0, plain = time + (asked - at), last = c->tick + step;
    if (step <= 0) { c->tick = 0; return asked; }
    if (loop) {
        const int late = !c->tick || last <= time - (on ? p : step) / 2 || last > time + step + p;
        g_sync.lates = late ? g_sync.lates + 1 : 0;
        if (late && (!on || (g_sync.lates > 2 && g_sync.lates % 120))) { /* on with it: there is no beat, or too much work to wait for it */
            c->tick = on ? sync_near(time - p / 2, g_sync.base + g_sync.offset, p) : time;
            return at;
        }
        long to = late ? time : last;
        if (on) {
            to = sync_near(to, g_sync.base + g_sync.offset, p);
            if (late) while (to < time) to += p;
            if (g_sync.skip) { g_sync.skip = 0; to += p; }
        }
        c->tick = to;
        return to > time ? at + (to - time) : at;
    }
    long to = c->tick && last > time - step / 2 && last <= time + 2 * step ? last : plain < time ? time : plain > time + step ? time + step : plain;
    if (g_sync.loop.tick) to = sync_near(to, g_sync.loop.tick + step / 2, step);
    while (to < time) to += step;
    c->tick = to;
    return at + (to - time);
}
/* When the frame that is being handed over is to come on the screen: as long after the last as that one is to stay, or as soon as it
 * can be ready. `shown`: when some frame did; `late`: how much later than it was to an earlier one came. 0: at once.
 * This also finds how late the loop may begin its frames, so that what the player does is seen as soon as can be: each is ready just
 * before its time, with as much to spare as it has turned out to need. */
static long sync_due(long time, long shown, int limit, long late)
{
    const long p = g_sync.period, step = (long)sync_every(limit) * p, base = shown ? shown : g_sync.base;
    const float gpu = g_sync.gpu > 0.0f && g_sync.gpu < 60.0f ? g_sync.gpu : 8.0f, most = 1.25e-6f * (float)p;
    if (!(g_sync.gpu_usual > 0.0f)) { g_sync.gpu_usual = gpu; g_sync.gpu_off = 0.5f; g_sync.spare = 2.5f; }
    const float off = gpu > g_sync.gpu_usual ? gpu - g_sync.gpu_usual : g_sync.gpu_usual - gpu;
    g_sync.gpu_usual += (gpu - g_sync.gpu_usual) * 0.05f;
    g_sync.gpu_off += (off - g_sync.gpu_off) * 0.03f;
    /* A frame that misses its time is seen, a few ms of delay are not: much more to spare at once, and only slowly less again. */
    if (late > 0) { if (!g_sync.behind && time - g_sync.since > 1000000000L) g_sync.spare += 1.6f; g_sync.behind++; } else { g_sync.behind = 0; g_sync.spare -= 0.0003f + (g_sync.spare > 2.5f ? (g_sync.spare - 2.5f) * 0.0002f : 0.0f); }
    /* All of them late: a frame too many is waiting its turn, and there is no refresh left over to catch up in. One is left out. */
    if (g_sync.behind > 15) { g_sync.behind = 0; g_sync.skip = 1; }
    g_sync.spare = g_sync.spare < 1.0f ? 1.0f : g_sync.spare > most ? most : g_sync.spare;
    const float needs = g_sync.gpu_usual + 2.0f * g_sync.gpu_off + (g_sync.lead > 0 ? (float)g_sync.lead * 1e-6f : 4.0f);
    const long ready = time + (long)(needs * 1e6f), spare = (long)(g_sync.spare * 1e6f);
    long due = g_sync.due + step;
    if (!g_sync.due || due < ready || due > ready + step + p) {
        due = sync_near(ready + spare, base, p);
        if (due < ready + spare) due += p;
    } else due = sync_near(due, base, p); /* the screen's beat is a hair off what it says */
    g_sync.due = due;
    long shift = (due - ready - spare) / 40;
    if (shift > step / 160) shift = step / 160;
    if (shift < -120000) shift = -120000;
    g_sync.offset = (g_sync.offset + shift) % p;
    return due - p / 2; /* well before it, and well after the one before */
}
