/* Player settings for the patched 0.13.5 build: stick dead zones, field of view, weapon size and gun volume.
 * Adds rows to the game's Graphics, Audio & Network and Game Controls pages and raises gun sounds past their cap. */
#include "tables.h"
#define PORT_MS_ABI
#include "xma_decoder.h"
typedef unsigned long u64; typedef unsigned int u32; typedef unsigned char u8;
extern void *dlopen(const char*,int); extern void *dlsym(void*,const char*);
extern int open(const char*,int,...); extern long read(int,void*,u64); extern long pread(int,void*,u64,long);
extern long write(int,const void*,u64); extern int close(int); extern int rename(const char*,const char*);
extern int mprotect(void*,u64,int); extern int clock_gettime(int,long*); extern void *memset(void*,int,u64); extern void *memcpy(void*,const void*,u64);
extern int ioctl(int,int,...); extern void *malloc(u64); extern void free(void*); extern int __android_log_write(int,const char*,const char*);

struct pad { short left, right; float fp_scale, follow_fov; u32 magic; float crosshair, spare; void *const *volatile hooks; };
typedef struct { int id, arg, enabled; char text[96], detail[128], hint[384]; } row_t;

enum { LEFT, RIGHT, FOV, WEAPON, GUNS, TAP, AIM, FLASH, SPRINT, DISTANT, SIGHTS, RECOIL, MUSIC, VOICES, FEET, GYRO_X, GYRO_Y, RUMBLE, DEVICE, METER, GYRO_WHEN, FLIP_GYRO, VIBRATE, RETICLE, GROWTH, CENTER, ARMOR, LEVEL, COUNT, ZERO = COUNT }; /* ZERO is a row with nothing to set */
enum { BY_DEVICE = 1, BY_CONTROLLER = 2 }; /* vibration; 0 off, 3 both */
enum { WHILE_AIMING = 1, ALWAYS }; /* gyro aiming; 0 off */
enum { FLIP_UP = 1, FLIP_SIDE = 2 }; /* inverted gyro: 0 off, 1 vertical, 2 horizontal, 3 both */
#define TAP_TICKS 4 /* 133 ms from the first bullet to the second; the rifle's own rate is 3 ticks (a tick is 1/30 s) */
enum { LOBBY = -2, CONTROLS = -1, DISPLAY = 0, GRAPHICS = 1, GAMEPLAY = 2, AUDIO = 3 }; /* the PC settings page a row is on; CONTROLS is Halo's own page, LOBBY the Bots menu of a custom game */
static const struct { int page; const char *key, *label, *about; int low, high, step, fallback; } k_rows[COUNT + 1] = {
    { CONTROLS, "left", "LEFT STICK DEAD ZONE", "How far the left stick moves before the game responds. Raise it if you drift. Press left or right to change it.", 0, 50, 1, 5 },
    { CONTROLS, "right", "RIGHT STICK DEAD ZONE", "How far the right stick moves before the game responds. Raise it if your aim drifts. Press left or right to change it.", 0, 50, 1, 5 },
    { GRAPHICS, "fov", "Field of View", "Wider shows more to the sides. 70 is standard. First person and vehicles only. Applies now.", 60, 120, 1, 85 },
    { GRAPHICS, "weapon", "Weapon Size", "How big your weapon and hands are on the screen. Scales with FOV: smaller in a wider view. A percentage stays the same at any field of view; 100% is standard. Applies now.", 0, 15, 1, 0 },
    { AUDIO, "guns", "Louder Weapons", "Makes all guns louder, yours and everyone else's, and your reloading and handling. Yours stay 40% louder than theirs. 1x is standard. High settings sound grittier.", 100, 1000, 100, 500 },
    { CONTROLS, "tap", "IMPROVE AR SINGLE SHOT DELAY", "Makes it easier to fire one bullet at a time with the assault rifle. Off is standard.", 0, 1, 1, 1 },
    { CONTROLS, "aim", "AIM STYLE", "Halo CE turns, sticks to enemies and bends bullets toward them the way Halo CE does. When you play together, everyone must use the same style.", 0, 1, 1, 0 },
    { GRAPHICS, "flash", "Flashlight", "Realistic: tap for a soft helmet light on or off. Hold for the Gun Spotlight on your assault rifle or shotgun, on or off.", 0, 1, 1, 1 },
    { CONTROLS, "sprint", "SPRINT", "Click the left stick while you run forward to sprint, and again to stop. Also ends when you let up, shoot, zoom, melee or throw. When you play together, everyone needs this version.", 0, 1, 1, 1 },
    { AUDIO, "distance", "Enhanced Weapon Effects", "How much distance changes the sound of other people's guns: duller and with a rolling echo. Starts at 15 m; higher builds faster. Off is the original game. Your own guns stay the same.", 0, 10, 1, 5 },
    { CONTROLS, "sights", "AIM DOWN SIGHTS", "No dual wielding while this is on. Hold the left trigger to aim, all the way for a second zoom. Grenades move to the left bumper; change them with left on the d-pad. Everyone you play with needs this version.", 0, 1, 1, 1 },
    { CONTROLS, "recoil", "RECOIL", "Your aim climbs with each shot, and you pull it back down. Not for guns with a scope.", 0, 1, 1, 1 },
    { AUDIO, "music", "Music Volume", "Music in the menus, levels and cutscenes. 100% is standard, 0% is off. Not in the videos, such as the opening movie. Applies now.", 0, 200, 10, 100 },
    { AUDIO, "voices", "Dialogue Volume", "Everyone who speaks, in missions, cutscenes and battle. 100% is standard, 0% is off. Not in the videos, such as the opening movie. Applies now.", 0, 200, 10, 100 },
    { AUDIO, "footsteps", "Footsteps Volume", "Everyone's footsteps, yours too, and the rattle of gear while sprinting. 100% is standard, 0% is off. Applies now.", 0, 200, 10, 100 },
    { CONTROLS, "gyrox", "GYRO HORIZONTAL", "How far your aim turns left and right as you turn the device.", 0, 12, 1, 4 }, /* by 25% */
    { CONTROLS, "gyroy", "GYRO VERTICAL", "How far your aim moves up and down as you tilt the device.", 0, 12, 1, 4 },
    { CONTROLS, "rumble", "CONTROLLER STRENGTH", "For USB controllers in Xbox mode, and Bluetooth ones that Android can rumble. Not Found: there is none. GameSir G8+ MFi: hold the 3-line and 3-dot buttons until the light turns green, then allow USB access.", 1, 8, 1, 4 }, /* by 25% */
    { CONTROLS, "device", "DEVICE STRENGTH", "How hard your phone, tablet or handheld vibrates. Not Found: it has no vibration motor.", 1, 4, 1, 4 }, /* by 25% */
    { DISPLAY, "meter", "FPS Meter", "Shows the frame rate in the top left corner. The graph shows how long each frame took over the last 3 seconds: spikes are stutters. Applies now.", 0, 2, 1, 0 },
    { CONTROLS, "gyroaim", "GYRO AIMING", "Aim by moving the device. Aiming: only while you hold the left trigger, with Aim Down Sights on. Always: all the time, in vehicles too.", 0, 2, 1, WHILE_AIMING },
    { CONTROLS, "flipgyro", "INVERT GYRO", "Flips gyro aiming: up and down (Vertical), left and right (Horizontal), or both.", 0, 3, 1, 0 },
    { CONTROLS, "vibration", "VIBRATION", "What vibrates along with the game: this device, your controller, or both. You feel a short buzz when you change it.", 0, 3, 1, BY_DEVICE | BY_CONTROLLER },
    { DISPLAY, "reticle", "Reticle Size", "How big the aiming reticle in the middle of the screen is, for every gun and vehicle. 100% is standard. Scopes stay as they are. Applies now.", 50, 200, 10, 100 },
    { DISPLAY, "growth", "Reticle Growth", "The reticle grows as your gun gets less accurate, by as much as its shots stray, and shrinks back as it recovers. Only what you see changes. Applies now.", 0, 1, 1, 1 },
    { DISPLAY, "center", "Centered Crosshair", "Puts the aiming reticle in the middle of the screen. Halo 3 has it lower. On foot only. Only what you see changes. Applies now.", 0, 1, 1, 0 },
    { GAMEPLAY, "armor", "Unlock All Armor", "Every armor piece can be chosen under Appearance, earned or not. Your progress and achievements stay as they are.", 0, 1, 1, 1 },
    { LOBBY, "botlevel", "Bot Difficulty", "", 0, 7, 1, 3 }, /* k_levels */
    { CONTROLS, "", "CALIBRATE ZERO POINT", "Stops your aim from slowly drifting while the device is still. Press A, then follow the steps: the device has to lie on a stable surface for a few seconds." },
};
#include "buttons.h"
static int g_value[COUNT + 1];
static int g_levels[8] = { 100, 100, 100, 4, 4, 4, 4, 0 }; /* music, voices, footsteps, gyro aiming sideways and up, rumble, the device's vibration and the FPS meter, as they are to be at the start */
static int g_aiming[2] = { WHILE_AIMING }; /* when gyro aiming works, and how it is flipped, at the start */
static int g_vibrate = BY_DEVICE | BY_CONTROLLER; /* what vibrates, at the start */
static int g_reticle_size = 100, g_growth = 1; /* percent, and whether it grows, at the start */
static int g_center, g_armor = 1, g_level = 3; /* the centered crosshair, all armor and the bots' level, at the start */
static char *g_base;
static void *g_hooks[46]; /* what stands in for the game's own code */
static struct pad *g_pad;
static char g_file[512], g_maps[32768];

static u64 len(const char *s) { u64 n = 0; while (s[n]) n++; return n; }
static void put(char *out, u64 cap, const char *s) { u64 n = len(out); while (*s && n + 1 < cap) out[n++] = *s++; out[n] = 0; }
static void put_int(char *out, u64 cap, int v) { char b[12]; int i = 11; b[11] = 0; do b[--i] = '0' + v % 10; while (v /= 10); put(out, cap, b + i); }
static char lower(char c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }

static float tan_(float), atan_(float);
static void see(u32 player, float sprinting);
/* What each player on this device sees: the view as a part of the game's, what the gun's is of its usual size, how far into a sprint,
 * and the gun's part of the view as the game last drew it (split screen has its own). */
static struct { volatile float scale, gun, sprint, drawn; } g_eyes[4];
#define WEAPON_LEAST 5 /* tenths; 0 goes with the view */
/* The gun's own field of view, as a part of the world's. At 19.14 degrees up and down from the middle it is as large as in the game. */
static float gun_view(void)
{
    const float size = (float)g_value[WEAPON] / 10.0f;
    return !g_value[WEAPON] ? 0.88f : g_value[WEAPON] == 10 ? k_weapon[g_value[FOV] - 60] : k_weapon[g_value[FOV] - 60] * atan_(0.34712f / size) / 0.33412f;
}
static void publish(void)
{
    const int fov = g_value[FOV];
    g_pad->left = (short)((32767 * g_value[LEFT] + 50) / 100);
    g_pad->right = (short)((32767 * g_value[RIGHT] + 50) / 100);
    g_pad->fp_scale = (float)fov / 70.0f;
    g_pad->follow_fov = (float)fov * 0.01745329252f;
    *(volatile float *)(g_base + 0x12f6350) = gun_view();
    for (u32 i = 0; i < 4; i++) if (g_eyes[i].scale > 0.0f) see(i, g_eyes[i].sprint);
    g_pad->crosshair = g_value[CENTER] ? 0.0f : 1.0f;
}
static volatile int g_trying; /* rows whose value is not saved until it has worked, by bit */
static void save(void)
{
    char text[768], tmp[520];
    text[0] = tmp[0] = 0;
    for (int i = 0; i < COUNT; i++) {
        put(text, sizeof text, k_rows[i].key); put(text, sizeof text, "=");
        put_int(text, sizeof text, g_trying >> i & 1 ? 0 : g_value[i]); put(text, sizeof text, "\n");
    }
    put(text, sizeof text, "version=2\n"); /* Tuning.java: without it, what were the defaults once are taken for untouched */
    put(tmp, sizeof tmp, g_file); put(tmp, sizeof tmp, ".new");
    int fd = open(tmp, 01 | 0100 | 01000, 0600); /* O_WRONLY|O_CREAT|O_TRUNC */
    if (fd < 0) return;
    const long n = (long)len(text);
    const int ok = write(fd, text, n) == n;
    if (close(fd) == 0 && ok) rename(tmp, g_file);
}

/* The player's own button layouts are in a file of their own beside the settings, which the launcher writes anew. */
static void own_file(char *out, u64 cap, const char *more) { out[0] = 0; put(out, cap, g_file); put(out, cap, ".buttons"); put(out, cap, more); }
static void own_save(void)
{
    char text[160], name[540], tmp[540];
    own_file(name, sizeof name, ""); own_file(tmp, sizeof tmp, ".new");
    const int n = bt_write(text), fd = open(tmp, 01 | 0100 | 01000, 0600); /* O_WRONLY|O_CREAT|O_TRUNC */
    if (fd < 0) return;
    const int ok = write(fd, text, (u64)n) == n;
    if (close(fd) == 0 && ok) rename(tmp, name);
}
static void find_odin(void)
{
    char model[96] = { 0 }; /* 92 at the most */
    void *const libc = dlopen("libc.so", 2);
    int (*const get)(const char *, char *) = libc ? (int (*)(const char *, char *))dlsym(libc, "__system_property_get") : 0;
    if (!get) return;
    get("ro.product.model", model);
    for (const char *m = model; *m; m++) if (m[0] == 'O' && m[1] == 'd' && m[2] == 'i' && m[3] == 'n') g_bt.odin = 1;
}
static void own_load(void)
{
    char text[160], name[540];
    own_file(name, sizeof name, "");
    find_odin();
    const int fd = open(name, 0); /* O_RDONLY */
    if (fd < 0) return;
    const long n = pread(fd, text, sizeof text, 0);
    close(fd);
    if (n > 0) bt_read(text, (int)n);
}
/* Whenever those settings may have changed: which rows there are, and what a layout made without them does. */
static void own_suit(void)
{
    g_bt.sights = g_value[SIGHTS] != 0; g_bt.sprints = g_value[SPRINT] != 0;
    for (int n = 0; n < BT_LAYOUTS; n++) bt_suit(n);
    if (g_bt.changed) { g_bt.changed = 0; own_save(); }
}

/* ---- gun sounds: tag indices by name, read from the current map file ---- */
static u8 g_reticles[0x10000 / 8]; /* the pictures of reticles, not of scopes */
static u8 g_guns[0x10000 / 8], g_shot[0x10000 / 8], g_rifle[0x10000 / 8], g_spiker[0x10000 / 8]; /* gun sounds; those that are shots whatever their class; assault rifle weapons; the Spiker's sounds */
static u8 g_felt[0x10000]; /* what a gun's shots feel like: 1 or 2 for the two sorts the game has most of, 4 for the rest */
static u8 g_other[0x10000]; /* sounds that go with guns: */
enum { FOLEY = 1, CRACK };
static volatile int g_gun_count;
static volatile int g_own[4][5]; /* each local player's unit and the weapons it carries */
static u32 g_scanned;
static u8 g_lock;

static int has(const char *s, const char *end, const char *word)
{
    const u64 n = len(word);
    for (; s + n <= end; s++) {
        u64 i = 0;
        while (i < n && lower(s[i]) == word[i]) i++;
        if (i == n) return 1;
    }
    return 0;
}
static int starts(const char *s, const char *end, const char *word)
{
    const u64 n = len(word);
    return s + n <= end && has(s, s + n, word);
}
static int is_gun_name(const char *s, const char *end)
{
    if (starts(s, end, "sound\\weapons\\")) {
        static const char *const others[] = { "impacts_riccs", "equipment", "assault_bomb", "ball\\", "flag\\", "frag_grenade",
            "plasma_grenade", "claymore_grenade", "firebomb", "energy_sword", "gravity_hammer" };
        s += 14;
        for (u64 i = 0; i < sizeof others / sizeof *others; i++) if (starts(s, end, others[i])) return 0;
        return 1;
    }
    if (starts(s, end, "sound\\vehicles\\"))
        return !has(s, end, "damage_effects") && !has(s, end, "expl") &&
            (has(s, end, "fire") || has(s, end, "gun") || has(s, end, "cannon") || has(s, end, "turret"));
    return 0;
}
/* The clatter of a gun, and a bullet going by, by their names. */
static int other_name(const char *s, const char *end)
{
    if (!starts(s, end, "sound\\weapons\\")) return 0;
    if (has(s, end, "eject") || has(s, end, "chain_spin")) return FOLEY;
    return has(s, end, "\\bullet_flyby") ? CRACK : 0;
}
/* The damage responses that shake the shooter's controller. */
static int felt_name(const char *s, const char *end)
{
    if (!has(s, end, "\\trigger_")) return 0;
    return has(s, end, "\\trigger_fullauto") ? 1 : has(s, end, "\\trigger_semiauto") ? 2 : has(s, end, "\\trigger_shotgun") || has(s, end, "\\trigger_sniper") || has(s, end, "\\trigger_launcher") || has(s, end, "\\trigger_rocket") ? 4 : 0;
}
static int is_rifle_name(const char *s, const char *end)
{
    return starts(s, end, "objects\\weapons\\") && has(s, end, "\\assault_rifle\\assault_rifle");
}
static int read_all(int fd, void *to, u64 size, long at)
{
    for (u64 done = 0; done < size;) {
        const long n = pread(fd, (char *)to + done, size - done, at + (long)done);
        if (n <= 0) return 0;
        done += (u64)n;
    }
    return 1;
}
static u32 be(const char *p, u32 at) { u32 v; __builtin_memcpy(&v, p + at, 4); return __builtin_bswap32(v); }
/* Opens the loaded map's own file and reads its header into `head`: the one whose tag count, name table size and checksum
 * are the loaded map's, whatever the file is called. Returns the file, or -1. */
static int open_map(char *head)
{
    char path[1024];
    const char *loaded = g_base + 0x142a978;
    const u32 count = *(const u32 *)(loaded + 0x2b4), size = *(const u32 *)(loaded + 0x2bc), sum = *(const u32 *)(loaded + 0x320);
    for (const char *p = g_maps; *p;) {
        const char *e = p; while (*e && *e != '\n') e++;
        const u64 length = (u64)(e - p);
        if (length && length < sizeof path) {
            for (u64 i = 0; i < length; i++) path[i] = p[i];
            path[length] = 0;
            const int fd = open(path, 0);
            if (fd >= 0) {
                if (read_all(fd, head, 0x500, 0) && be(head, 0) == 0x68656164u && be(head, 4) == 11 && be(head, 0x2b4) == count &&
                    be(head, 0x2bc) == size && (be(head, 0x320) == sum || __builtin_bswap32(be(head, 0x320)) == sum)) return fd;
                close(fd);
            }
        }
        p = *e ? e + 1 : e;
    }
    return -1;
}
static int g_scan_state, g_retry;
static void scan_map(void)
{
    char name[33], line[160];
    int found = 0, state = 0;
    for (int i = 0; i < 32; i++) name[i] = g_base[0x142ab04 + i];
    name[32] = 0;
    g_gun_count = 0;
    memset(g_other, 0, sizeof g_other);
    memset(g_felt, 0, sizeof g_felt);
    memset(g_guns, 0, sizeof g_guns);
    memset(g_reticles, 0, sizeof g_reticles);
    memset(g_shot, 0, sizeof g_shot);
    memset(g_rifle, 0, sizeof g_rifle);
    memset(g_spiker, 0, sizeof g_spiker);
    char *head = malloc(0x500), *names = 0; u32 *index = 0;
    int fd = -1;
    if (head && (fd = open_map(head)) >= 0) {
        const u32 count = be(head, 0x2b4), size = be(head, 0x2bc), base = be(head, 0x46c);
        state = 1;
        if (count && count <= 0x10000 && size && size <= 0x2000000) {
            index = malloc((u64)count * 4); names = malloc(size);
            if (index && names && read_all(fd, index, (u64)count * 4, (long)(u32)(base + be(head, 0x2c0))) &&
                read_all(fd, names, size, (long)(u32)(base + be(head, 0x2b8)))) {
                state = 2;
                for (u32 i = 0; i < count; i++) {
                    const u32 at = __builtin_bswap32(index[i]);
                    if (at >= size) continue;
                    const char *e = names + at; while (e < names + size && *e) e++;
                    if (is_gun_name(names + at, e)) { g_guns[i >> 3] |= (u8)(1 << (i & 7)); found++; }
                    if (starts(names + at, e, "ui\\chud\\bitmaps\\hud_") && has(names + at, e, "reticles")) g_reticles[i >> 3] |= (u8)(1 << (i & 7));
                    if (has(names + at, e, "_person_fire")) g_shot[i >> 3] |= (u8)(1 << (i & 7));
                    g_other[i] = (u8)other_name(names + at, e);
                    g_felt[i] = (u8)felt_name(names + at, e);
                    if (starts(names + at, e, "sound\\weapons\\spike_rifle\\")) g_spiker[i >> 3] |= (u8)(1 << (i & 7));
                    if (is_rifle_name(names + at, e)) g_rifle[i >> 3] |= (u8)(1 << (i & 7));
                }
            }
        }
    }
    if (fd >= 0) close(fd);
    free(index); free(names); free(head);
    g_scan_state = state;
    __atomic_store_n(&g_gun_count, found, __ATOMIC_RELEASE);
    line[0] = 0;
    put(line, sizeof line, "map "); put(line, sizeof line, name); put(line, sizeof line, " state "); put_int(line, sizeof line, state);
    put(line, sizeof line, " gun tags "); put_int(line, sizeof line, found);
    __android_log_write(4, "Halo3Tuning", line);
}
/* The loaded map: its name and checksum together. 0 while a map is unloaded or half loaded, when it has no name yet. */
static u32 map_key(void)
{
    u32 key = *(volatile u32 *)(g_base + 0x142ac98) ^ 2166136261u;
    if (!g_base[0x142ab04]) return 0;
    for (int i = 0; i < 32 && g_base[0x142ab04 + i]; i++) key = (key ^ (u8)g_base[0x142ab04 + i]) * 16777619u;
    return key ? key : 1;
}
static void ensure_scanned(void)
{
    const u32 key = map_key();
    if (!key) return;
    if (key == __atomic_load_n(&g_scanned, __ATOMIC_ACQUIRE) && (g_scan_state == 2 || g_retry <= 0)) return;
    if (__atomic_test_and_set(&g_lock, __ATOMIC_ACQUIRE)) return; /* another thread is on it */
    if (key != g_scanned) { g_retry = 2000; scan_map(); __atomic_store_n(&g_scanned, key, __ATOMIC_RELEASE); }
    else if (g_scan_state != 2 && --g_retry % 400 == 0) scan_map(); /* the file could not be read: five more tries */
    __atomic_clear(&g_lock, __ATOMIC_RELEASE);
}
/* What the loaded tags themselves say, which needs no file. */
static const char *tag_memory(u32 at) { return (*(const char *const *const *)(g_base + 0x12775c0))[at >> 16] + at; }
static const char *tag_get(u32 tag)
{
    const char *instances = *(const char *const *)(g_base + 0x142d980);
    const u32 at = instances ? *(const u32 *)(instances + (u64)tag * 8 + 4) : 0;
    return at ? tag_memory(at) : 0;
}
/* Sound classes that come with a gun but are no shots: ready, reload, empty, overheat, idle, melee, animation, things dropped,
 * sword hits, zoom. */
static int is_handling(int class_) { return (class_ >= 5 && class_ <= 14 && class_ != 8) || class_ == 42 || class_ == 50; }
static int is_gun_sound(u32 tag)
{
    const char *sound = tag_get(tag);
    if (__atomic_load_n(&g_gun_count, __ATOMIC_ACQUIRE))
        return (g_guns[tag >> 3] >> (tag & 7) & 1) && g_other[tag] != FOLEY && (g_shot[tag >> 3] >> (tag & 7) & 1 || !sound || !is_handling((u8)sound[2]));
    return sound && (sound[2] == 4 || sound[2] == 15); /* sound classes weapon_fire, weapon_fire_lod */
}
/* The player's own handling of a gun follows Louder Guns too, or it is lost next to the shots: as recorded, a reload is only some
 * 3 dB below a shot. But a shot turned up is held at full scale, where a click turned up as far would only get harsh, so it
 * stops at 10 dB, a little over 3x. */
#define HANDLING 10.0f
static int is_handled(u32 tag)
{
    const char *sound = tag_get(tag);
    if (!sound) return 0;
    if (!__atomic_load_n(&g_gun_count, __ATOMIC_ACQUIRE)) return is_handling((u8)sound[2]) && sound[2] < 13; /* the others are not only guns' */
    if (!(g_guns[tag >> 3] >> (tag & 7) & 1)) return 0;
    return !is_gun_sound(tag) && (g_other[tag] == FOLEY || is_handling((u8)sound[2]));
}
/* The kill type of a weapon's first barrel, which tells the weapons apart (16 assault rifle); -1 without one. */
static int barrel_type(const char *weapon)
{
    if (!weapon || !*(const u32 *)(weapon + 0x45c) || !*(const u32 *)(weapon + 0x460)) return -1;
    return (u8)tag_memory(*(const u32 *)(weapon + 0x460))[0x94];
}
static int is_rifle(u32 tag)
{
    if (g_rifle[tag >> 3] >> (tag & 7) & 1) return 1;
    return barrel_type(tag_get(tag)) == 16;
}
/* ---- hooks ---- */
static float root(float x) { __asm__("fsqrt %s0, %s1" : "=w"(x) : "w"(x)); return x; }
#define ORIG(n) (g_base + 0x9b8264 + 28 * (n) + 20)
/* Whether a playing gun sound is a local player's own. The game plays those "in the head" (mode 0 in the high half of +0x23)
 * rather than at a place in the world, or, for some loops, at a place relative to the listener (+0x20 bit 0). A few sounds
 * are always placed in the world; for those, the object they come from (+0x10) is one of the player's. Those a muzzle effect
 * plays name no gun at all, so there the place decides: within arm's reach (0.6 units, 1.8 m) of the player's ears. */
static int at_listener(const char *sound)
{
    const char *listeners = *(const char *const *)(g_base + 0x2395e90);
    const int index = *(const signed char *)(sound + 0xbd);
    if (!listeners || index < 0 || index > 3 || sound[0x22] || (*(const unsigned short *)(sound + 0x20) & 3)) return 0;
    const char *l = listeners + 0xac + 0x50 * index;
    if (!l[0xa]) return 0;
    const float *p = (const float *)(sound + 0x2c), *q = (const float *)(l + 0x34);
    const float x = p[0] - q[0], y = p[1] - q[1], z = p[2] - q[2];
    return x * x + y * y + z * z < 0.36f;
}
static int own_sound(const char *sound)
{
    if (!(*(const u8 *)(sound + 0x23) >> 4)) return 1;
    if (sound[2]) return (*(const unsigned short *)(sound + 0x20) & 1) || at_listener(sound);
    const int object = *(const int *)(sound + 0x10);
    for (int i = 0; object != -1 && object != 0 && i < 20; i++) if (g_own[i / 5][i % 5] == object) return 1;
    return object == -1 && at_listener(sound);
}
/* How far a sound's place is from the player's ears, in 3.05 m units; -1 when it has none. */
static float sound_distance(const char *sound)
{
    const char *listeners = *(const char *const *)(g_base + 0x2395e90);
    const int index = *(const signed char *)(sound + 0xbd);
    if (!listeners || index < 0 || index > 3 || sound[0x22] || (*(const unsigned short *)(sound + 0x20) & 3)) return -1.0f;
    const char *l = listeners + 0xac + 0x50 * index;
    if (!l[0xa]) return -1.0f;
    const float *p = (const float *)(sound + 0x2c), *q = (const float *)(l + 0x34);
    const float x = p[0] - q[0], y = p[1] - q[1], z = p[2] - q[2], squared = x * x + y * y + z * z;
    return squared < 1e8f ? root(squared) : -1.0f;
}
/* ---- how a shot sounds from afar ----
 * The game has two recordings of most guns, near and far, works out for each playing sound how much distance and walls take
 * off, delays it by the speed of sound, and sends it to the speakers and to the reverb of the room the listener is in. What
 * follows builds on that. On the game's side, `boosted` notes for every playing gun how far away it is; on the mixer's side,
 * `shape_voice` gets each voice's 256 samples just before they go out and gives them their loudness, tone, width and echo.
 * The player's own guns are left as recorded, but for Louder Guns. */
static float log_2(float x) { union { float f; u32 u; } v = { x }; const float e = (float)((int)(v.u >> 23) - 127); v.u = (v.u & 0x7fffff) | 0x3f800000; return e + (2.0f - v.f / 3.0f) * v.f - 5.0f / 3.0f; }
static float exp_2(float x)
{
    union { float f; u32 u; } v;
    x = x < -30.0f ? -30.0f : x > 30.0f ? 30.0f : x;
    const int whole = (int)(x + 64.0f) - 64;
    const float t = x - (float)whole;
    v.u = (u32)(whole + 127) << 23;
    return v.f * (1.0f + t * (0.6956f + t * (0.2262f + t * 0.0782f)));
}
static float clamp(float x, float low, float high) { return x < low ? low : x > high ? high : x; }
#define METERS 3.048f
#define POINTS 7
static const float k_far[POINTS] = { 3.0f, 10.0f, 30.0f, 60.0f, 100.0f, 200.0f, 300.0f };
static const float k_tone[POINTS] = { 20000.0f, 13000.0f, 7500.0f, 4700.0f, 3000.0f, 1500.0f, 900.0f }; /* highs above this go */
static const float k_punch[POINTS] = { 0.0f, 0.15f, 0.45f, 0.6f, 0.7f, 0.8f, 0.8f }; /* what is added around 170 Hz */
static const float k_echo[POINTS] = { 0.0f, 0.15f, 0.45f, 0.8f, 1.15f, 1.5f, 1.7f }; /* reverb for each part of direct sound */
static const float k_near[POINTS] = { 1.0f, 1.0f, 0.85f, 0.6f, 0.4f, 0.3f, 0.3f };  /* of the near recording */
static const float k_away[POINTS] = { 0.0f, 0.15f, 0.55f, 0.85f, 1.0f, 1.0f, 1.0f }; /* of the far one */
static const float k_clatter[POINTS] = { 1.0f, 0.3f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
static float along(const float *k, float meters) /* between the points, even in octaves */
{
    if (meters <= k_far[0]) return k[0];
    for (int i = 1; i < POINTS; i++) if (meters < k_far[i]) {
        const float t = log_2(meters / k_far[i - 1]) / log_2(k_far[i] / k_far[i - 1]);
        return k[i - 1] + (k[i] - k[i - 1]) * clamp(t, 0.0f, 1.0f);
    }
    return k[POINTS - 1];
}
/* How far away a gun is taken to be for its tone, body and echo. Up to CLEAN it is as recorded. From there on the effect
 * grows, at 1x to that of the real distance at 150 m; the setting has it grow faster, but never start any closer. */
#define CLEAN 15.0f
static float effective(float meters, int strength)
{
    if (meters <= CLEAN) return k_far[0];
    const float to = k_far[0] * exp_2((1.7f + 0.26f * (float)(strength - 1)) * log_2(meters / CLEAN));
    return to < 300.0f ? to : 300.0f;
}
/* Loudness by distance: 2.2 dB down for each doubling from 3 m on, so most of the drop comes early and the rest has a long tail. */
static float falloff(float meters) { return meters <= 3.0f ? 1.0f : exp_2(-0.3654f * log_2(meters / 3.0f)); }
#define FAR_RANGE 110.0f /* 335 m; 70 on the disc */
static volatile int g_classes = -1; /* the sound classes tag */
/* What the game itself takes off for distance: its curve, from the sound's own numbers or its class's. 0: out of range. */
static float game_falloff(const char *sound_tag, float d, float *range)
{
    const char *gestalt = *(const char *const *)(g_base + 0x2395e40), *classes = g_classes < 0 ? 0 : tag_get((u32)g_classes);
    const int index = *(const short *)(sound_tag + 0xc), kind = (u8)sound_tag[2];
    *range = FAR_RANGE;
    if (!gestalt || !classes || index < 0 || kind >= *(const int *)classes || !*(const u32 *)(gestalt + 0x10) || !*(const u32 *)(classes + 4)) return -1.0f;
    const float *own = (const float *)(tag_memory(*(const u32 *)(gestalt + 0x10)) + 0x44 * index);
    const float *class_ = (const float *)(tag_memory(*(const u32 *)(classes + 4)) + 0x98 * kind + 0x34);
    float v[4]; /* silence, attack, minimum, maximum */
    for (int i = 0; i < 4; i++) v[i] = *(const u32 *)own >> i & 1 ? class_[i] : own[1 + i];
    float low = v[2], high = v[3], x = d;
    *range = high;
    if (d < v[1]) { low = v[3] - v[1]; high = v[3] - v[0]; x = v[3] - d; } /* fading in */
    if (!(high > low)) return -1.0f;
    low = low > 0.0001f ? low : 0.0001f;
    return x <= low ? 1.0f : x >= high ? 0.0f : low / x * (high - x) / (high - low);
}
/* ---- the rattle of a sprinter's gear ----
 * Every step of a sprinter also shakes something loose: ammunition in a belt, a holstered pistol, a bit of metal, at random. The
 * three recordings are the game's own, but a level only has them at hand in some of its parts, if at all. All levels share the
 * file they are in, shared.map, so `rattle_load` takes them from there, once, on a thread of its own, and cuts them up. A clip is
 * mixed into the samples of the footstep it goes with, so it comes from the same place and fades with the same distance. */
enum { CLIPS = 40, CLIP = 15876 }; /* samples of 44100 a second: 0.36 s */
static struct { short *pcm; int count; float gain; } g_clip[CLIPS];
static int g_clip_from[3], g_clip_to[3]; /* of each kind */
static volatile int g_clips;             /* kinds that are there; set last */
#define RATTLE 0.00083f /* loudness of a clip, squared and over time, for a fifth of that of a footstep on the disc */
static const struct { u32 at, sign[4]; int channels, cut, parts; struct { u32 at, bytes; } part[5]; } k_rattle[3] = {
    /* sound\weapons\chain_gun\ammo_rattle: long, cut into one clip after the other */
    { 0xa53e000, { 0x34000100, 0x07b9fc03, 0x800016d4, 0x731751ae }, 1, 1, 2, { { 0, 0xb000 }, { 0xb000, 0xb000 } } },
    /* sound\characters\elite\pistol_rattle */
    { 0x7c56000, { 0x40000100, 0x0559fc03, 0x80001534, 0x731749bb }, 1, 0, 5, { { 0, 0x1000 }, { 0x1000, 0x1800 }, { 0x2800, 0x1000 },
        { 0x3800, 0x1800 }, { 0x5000, 0x1000 } } },
    /* sound\materials\hard\metal_thin\hum_object_rattly_small */
    { 0x8af4000, { 0x38000100, 0x09a7fc01, 0xc0010203, 0x0a051cc5 }, 2, 0, 5, { { 0, 0x3800 }, { 0x3800, 0x3800 }, { 0x7000, 0x3000 },
        { 0xa000, 0x4800 }, { 0xe800, 0x4800 } } } };
static float clip_shape(int i) /* in at once, out over the clip; ends at nothing */
{
    float g = i < 529 ? (float)i / 529.0f : i < 4498 ? 1.0f : exp_2((float)(4498 - i) * (1.442695f / 2940.0f));
    if (i > CLIP - 1200) g *= (float)(CLIP - i) / 1200.0f;
    return g;
}
static void clip_add(const float *x, int count, int *clips)
{
    float sum = 0.0f, top = 0.0f;
    if (count > CLIP) count = CLIP;
    if (*clips >= CLIPS || count < 2000) return;
    for (int i = 0; i < count; i++) {
        const float v = x[i] * clip_shape(i), a = v < 0.0f ? -v : v;
        sum += v * v;
        if (a > top) top = a;
    }
    if (sum < 0.1f) return; /* next to silent */
    short *const pcm = malloc((u64)count * 2);
    if (!pcm) return;
    for (int i = 0; i < count; i++) pcm[i] = (short)(x[i] * clip_shape(i) / top * 32000.0f * (i > count - 200 ? (float)(count - i) / 200.0f : 1.0f));
    float gain = root(RATTLE * 44100.0f / sum);
    if (gain * top > 0.9f) gain = 0.9f / top; /* as loud as a footstep's own peak at most */
    g_clip[*clips].pcm = pcm; g_clip[*clips].count = count; g_clip[*clips].gain = gain * top / 32000.0f;
    ++*clips;
}
static int open_shared(void)
{
    char path[1024];
    for (const char *p = g_maps; *p;) {
        const char *e = p; while (*e && *e != '\n') e++;
        const u64 length = (u64)(e - p);
        if (length > 11 && length < sizeof path && starts(e - 11, e, "/shared.map")) {
            memcpy(path, p, length); path[length] = 0;
            const int fd = open(path, 0);
            if (fd >= 0) return fd;
        }
        p = *e ? e + 1 : e;
    }
    return -1;
}
static int signed_so(const char *p, const u32 *sign) { return be(p, 0) == sign[0] && be(p, 4) == sign[1] && be(p, 8) == sign[2] && be(p, 12) == sign[3]; }
/* Where the recordings are: always the same place on the disc this was made with, else looked for. */
static int rattle_find(int fd, long at[3])
{
    char head[16];
    int found = 0;
    for (int k = 0; k < 3; k++) { at[k] = read_all(fd, head, 16, (long)k_rattle[k].at) && signed_so(head, k_rattle[k].sign) ? (long)k_rattle[k].at : -1; found += at[k] >= 0; }
    if (found == 3) return 3;
    enum { PIECE = 0x100000 };
    char *const piece = malloc(PIECE);
    for (long o = 0; piece && found < 3; o += PIECE) {
        const long n = pread(fd, piece, PIECE, o);
        if (n <= 0) break;
        for (long i = 0; i + 16 <= n; i += 0x800) for (int k = 0; k < 3; k++) if (at[k] < 0 && signed_so(piece + i, k_rattle[k].sign)) { at[k] = o + i; found++; }
        if (n < PIECE) o += (n & ~0x7ffl) - PIECE; /* a short read: go on from there */
        if (n < 0x800) break;
    }
    free(piece);
    return found;
}
static void rattle_load(void)
{
    long at[3];
    int clips = 0, kinds = 0;
    const int fd = open_shared();
    if (fd < 0) { __android_log_write(5, "Halo3Tuning", "No shared.map: no rattle while sprinting"); return; }
    if (rattle_find(fd, at)) {
        char *const memory = malloc(xma_decoder_size() + 16), *const data = malloc(0x10000);
        unsigned char *const frame = malloc(XMA_FRAME_BUFFER_BYTES);
        float *const all = malloc((u64)(CLIP + 1024) * 4), out[2 * XMA_SAMPLES_PER_FRAME];
        xma_decoder *const decoder = (xma_decoder *)(((u64)memory + 15) & ~15ull);
        for (int k = 0; memory && data && frame && all && k < 3; k++) {
            const int first = clips;
            for (int p = 0; at[k] >= 0 && p < k_rattle[k].parts; p++) {
                xma_cursor cursor;
                const u32 bytes = k_rattle[k].part[p].bytes;
                int have = -576, whole = 0; /* what a decoder is behind, and the first 9 ms, for a softer start */
                if (!read_all(fd, data, bytes, at[k] + (long)k_rattle[k].part[p].at) || !xma_decoder_init(decoder, 44100, (unsigned)k_rattle[k].channels)) break;
                xma_cursor_init(&cursor, data, bytes, 0);
                while (!whole) {
                    const unsigned bits = xma_cursor_next_frame(&cursor, frame);
                    if (!bits) break;
                    xma_decoder_decode_frame(decoder, frame, bits, out);
                    for (int i = 0; i < (int)XMA_SAMPLES_PER_FRAME && !whole; i++, have++) {
                        if (have < 0) continue;
                        all[have] = k_rattle[k].channels > 1 ? 0.5f * (out[i] + out[XMA_SAMPLES_PER_FRAME + i]) : out[i];
                        if (have == CLIP - 1) { clip_add(all, CLIP, &clips); have = -1; whole = !k_rattle[k].cut; }
                    }
                }
                if (have > 0) clip_add(all, have, &clips);
            }
            if (clips > first) { g_clip_from[kinds] = first; g_clip_to[kinds] = clips; kinds++; }
        }
        free(all); free(frame); free(data); free(memory);
    }
    close(fd);
    __atomic_store_n(&g_clips, kinds, __ATOMIC_RELEASE);
    char line[80] = "rattle clips ";
    put_int(line, sizeof line, clips);
    __android_log_write(4, "Halo3Tuning", line);
}
static u32 chance(void) /* on the mixer's thread */
{
    static u32 x = 2463534242u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return x;
}
/* A sprinter's footsteps are 56% louder (20%, and 30% on top), and the rattle in them with them, for everybody who hears them. The player's own name the character that makes them; any
 * other step is only a place in the world, so there it is one within 2.7 m of where a sprinting player was just now (kept by
 * sprint_scale). That is settled when the step is first heard, and holds until it has died away. */
#define STEPS 3.8625f /* dB */
static struct { volatile float at[3]; volatile double when; } g_runner[16];
static struct { const char *volatile hands; volatile float more, low; volatile int pistol; } g_bob[4];
static double now(void);
static float step_db(const char *sound, u32 tag, int *rattles)
{
    static struct { u32 play; float db; int rattles; } heard[64];
    static double last[20]; /* each runner's last rattle: a step may be more than one sound */
    static u32 next;
    const char *t = tag_get(tag);
    if (!t || t[2] != 18) return 0.0f; /* class unit_footsteps */
    const u32 play = ((u32)(u64)sound ^ (u32)*(const unsigned short *)sound << 16 ^ tag * 2654435761u) | 1u;
    for (int i = 0; i < 64; i++) if (heard[i].play == play) { *rattles = heard[i].rattles; return heard[i].db; }
    int fast = 0, who = -1;
    if (!(*(const u8 *)(sound + 0x23) >> 4)) {
        const int object = *(const int *)(sound + 0x10);
        for (int i = 0; i < 4; i++) if (g_bob[i].low > 0.25f && (object == -1 || object == g_own[i][0])) { fast = 1; who = i; }
    } else if (g_value[SPRINT]) {
        const float *p = (const float *)(sound + 0x2c);
        const double time = now();
        for (int i = 0; i < 16; i++) {
            const float x = p[0] - g_runner[i].at[0], y = p[1] - g_runner[i].at[1], z = p[2] - g_runner[i].at[2];
            if (time - g_runner[i].when < 0.25 && x * x + y * y + z * z < 0.81f) { fast = 1; who = 4 + i; }
        }
    }
    const u32 k = next++ & 63;
    const double since = who < 0 ? 0.0 : now() - last[who];
    heard[k].rattles = who >= 0 && (since > 0.15 || since < 0.0);
    if (heard[k].rattles) last[who] = now();
    *rattles = heard[k].rattles;
    heard[k].db = fast ? STEPS : 0.0f; heard[k].play = play;
    return heard[k].db;
}
/* The Spiker is 2 to 7 dB below the other guns on the disc: 30% more for its shots and its handling, not for what its spikes
 * hit. The player's own is held at full scale when turned up, which takes part of that back, so it is driven harder. */
#define SPIKER 1.3f
static float spiker_db(u32 tag)
{
    static const float more[4] = { 2.279f, 2.6f, 3.4f, 4.0f };
    const char *sound = tag_get(tag);
    if (!sound || !(g_spiker[tag >> 3] >> (tag & 7) & 1) || !((sound[2] >= 4 && sound[2] <= 12) || sound[2] == 15)) return 0.0f;
    const int times = g_value[GUNS] / 100;
    return sound[2] != 4 && sound[2] != 15 ? more[0] : more[times < 1 ? 0 : times > 4 ? 3 : times - 1];
}
/* The volume settings for whole kinds of sounds, by the class the game puts each sound in. */
static float level_db(u32 tag)
{
    const char *t = tag_get(tag);
    const int kind = t ? (u8)t[2] : -1;
    const int row = kind == 18 ? FEET : kind == 32 || kind == 38 ? MUSIC : /* music, cinematic_music */
        kind == 19 || (kind >= 45 && kind <= 48) ? VOICES : -1; /* unit_dialog, cortana_mission, cortana_gravemind_channel, mission_dialog, cinematic_dialog */
    if (row < 0 || g_value[row] == 100) return 0.0f;
    return g_value[row] <= 0 ? -120.0f : 6.0206f * log_2((float)g_value[row] * 0.01f);
}
enum { NOT_GUN, MINE, NEAR, FAR, CLATTER, STEP };
static struct source { volatile int kind; volatile u32 play; volatile float meters, level; } g_sources[256];
/* Notes what a playing sound is, under the number of the mixer's voice that plays it. */
static void note(const char *sound, int kind, float meters, float level)
{
    const char *channels = *(const char *const *)(g_base + 0x2395e80);
    const int channel = *(const short *)(sound + 0xc4);
    const int voice = channels && channel >= 0 && channel < 1024 ? *(const short *)(channels + 0x30 * channel + 0xc) : -1;
    if (voice < 0 || voice >= 256) return;
    struct source *const s = &g_sources[voice];
    const u32 play = (u32)(u64)sound ^ (u32)*(const unsigned short *)sound << 16 ^ *(const u32 *)(sound + 0xc) * 2654435761u;
    if (play != s->play) __atomic_store_n(&s->kind, NOT_GUN, __ATOMIC_SEQ_CST); /* while the rest changes */
    s->meters = meters; s->level = level; s->play = play;
    __atomic_store_n(&s->kind, kind, __ATOMIC_RELEASE);
}
/* 40% less than the player's own, and the difference between a sound at a place, which is louder by 3 dB at the ears, and one
 * that is played on both sides alike. */
#define THEIRS (0.70710678f / 1.4f)
__attribute__((visibility("hidden"))) float boosted(const char *sound, float decibels)
{
    ensure_scanned();
    const u32 tag = *(const unsigned short *)(sound + 0xc);
    const int v = g_value[GUNS], other = g_other[tag], gun = is_gun_sound(tag);
    const float spiker = spiker_db(tag);
    if (own_sound(sound) && is_handled(tag)) { const float up = k_db[v / 100 - 1]; note(sound, MINE, 0.0f, 1.0f); return decibels + spiker + (up < HANDLING ? up : HANDLING); }
    if (!gun && !other) {
        int rattles = 0;
        const float db = step_db(sound, tag, &rattles);
        note(sound, rattles ? STEP : NOT_GUN, 0.0f, 1.0f);
        return decibels + spiker + db + level_db(tag);
    }
    if (other == CRACK || !g_value[DISTANT]) { note(sound, gun && other != CRACK ? MINE : NOT_GUN, 0.0f, 1.0f); return gun && other != CRACK ? decibels + spiker + k_db[v / 100 - 1] : decibels + spiker; }
    if (own_sound(sound)) { note(sound, MINE, 0.0f, 1.0f); return gun ? decibels + spiker + k_db[v / 100 - 1] : decibels; }
    const char *t = tag_get(tag);
    const int kind = other == FOLEY ? CLATTER : t && t[2] == 15 ? FAR : t && t[2] == 4 ? NEAR : NOT_GUN;
    const float d = sound_distance(sound);
    if (kind == NOT_GUN || !t) { note(sound, NOT_GUN, 0.0f, 1.0f); return decibels + spiker; }
    const float meters = d < 0.0f ? 15.0f : d * METERS;
    float range, level = THEIRS, game = d < 0.0f ? -1.0f : game_falloff(t, d, &range);
    if (game >= 0.0f) level *= falloff(meters) * clamp((range - d) / (0.15f * range), 0.0f, 1.0f) / (game > 0.004f ? game : 0.004f);
    level *= kind == CLATTER ? along(k_clatter, meters) : along(kind == FAR ? k_away : k_near, effective(meters, 1));
    if (kind == FAR) level *= 2.0f; /* these are 9 to 15 dB down on the disc, for a much slower falloff */
    note(sound, kind, meters, (level < 2.5f ? level : 2.5f) * (spiker > 0.0f ? SPIKER : 1.0f)); /* the far recording fades in where the game all but mutes it */
    return kind == CLATTER ? decibels : decibels + k_db[v / 100 - 1];
}
/* The game's master limiter holds the whole mix at -1 dBFS and starts at -6, so a gun already at full level comes out the
 * same however far it is turned up: the limiter takes the gain straight back. What makes it louder is more body under the
 * same peak: its samples are bent into full scale. */
static void bend(float *mix, int count)
{
    for (int i = 0; i < count; i++) {
        const float x = mix[i], a = x < 0.0f ? -x : x;
        if (a <= 0.5f) continue;
        float u = (a - 0.5f) * 2.0f; /* straight to half scale, then a tanh curve that levels off at full scale */
        u = u > 3.0f ? 3.0f : u;
        const float bent = 0.5f + 0.5f * (u * (27.0f + u * u) / (27.0f + 9.0f * u * u));
        mix[i] = x < 0.0f ? -bent : bent;
    }
}
/* ---- on the mixer's thread ---- */
enum { FRAMES = 256, SLOTS = 96 };
struct passes { float a, b, c, d; };
static struct slot { /* what a voice being worked on remembers from its last 256 samples */
    int voice; u32 play, used; float gain, tone; struct passes low[2], punch[2];
    int clip; float at, pace, much; /* of a rattle: which, how far in, how fast and how loud */
} g_slots[SLOTS];
static u32 g_clock;
static struct slot *slot_for(int voice, u32 play)
{
    struct slot *oldest = &g_slots[0];
    g_clock++;
    for (int i = 0; i < SLOTS; i++) {
        struct slot *const s = &g_slots[i];
        if (s->voice == voice + 1 && s->play == play) { s->used = g_clock; return s; }
        if (s->used < oldest->used) oldest = s;
    }
    memset(oldest, 0, sizeof *oldest);
    oldest->voice = voice + 1; oldest->play = play; oldest->used = g_clock; oldest->gain = -1.0f;
    return oldest;
}
static float *bus(const char *send, int planes) /* where a send goes; 0 when there is nothing there */
{
    const char *to = *(const char *const *)send;
    return to && *(const int *)(to + 0x30) >= planes ? *(float *const *)(to + 0x1988) : 0;
}
/* The levels a send carries this voice at, left and right. */
static void send_levels(const char *send, float *left, float *right)
{
    const u32 entries = *(const u32 *)(send + 8);
    for (u32 k = 0; k < entries && k < 36; k++) {
        const u8 *e = (const u8 *)send + 0xc + 12 * k;
        const float v = *(const float *)(e + 4);
        if (e[1] == 0) *left += v; else if (e[1] == 1) *right += v;
    }
}
static void low_pass(float *x, struct passes *f, float hertz) /* 12 dB an octave */
{
    const float w = clamp(hertz, 60.0f, 15000.0f) * (3.14159265f / 48000.0f), g = w * (15.0f - w * w) / (15.0f - 6.0f * w * w);
    const float k = 1.41421356f, a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
    float a = f->a, b = f->b;
    for (int i = 0; i < FRAMES; i++) {
        const float v3 = x[i] - b, v1 = a1 * a + a2 * v3, v2 = b + a2 * a + a3 * v3;
        a = 2.0f * v1 - a; b = 2.0f * v2 - b; x[i] = v2;
    }
    f->a = a + 1e-20f; f->b = b + 1e-20f;
}
static void punch(float *x, struct passes *f, float amount) /* a wide rise around 170 Hz */
{
    const float g = 0.011127f, k = 1.2f, a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
    float a = f->a, b = f->b;
    for (int i = 0; i < FRAMES; i++) {
        const float v3 = x[i] - b, v1 = a1 * a + a2 * v3, v2 = b + a2 * a + a3 * v3;
        a = 2.0f * v1 - a; b = 2.0f * v2 - b; x[i] += amount * k * v1;
    }
    f->a = a + 1e-20f; f->b = b + 1e-20f;
}
/* The rolling echo of other people's shots. The game's own reverb is that of the room the listener is in, which outdoors is next
 * to nothing. This one is a single echo for all guns. Each shot is first broken up into 52 reflections for each side, at uneven
 * times over 43 ms: evenly repeating delays that short are heard as a buzz. Four long strings that feed each other, duller with
 * every round, then make the roll, 1.8 s to die away. It goes out with the first voice of each block of samples. */
enum { STRINGS = 4, STRING = 8192, BITS = 52, AGO = 4096 };
static const short k_bits[2][BITS] = { /* samples ago; the other way up where negative, less one */
    { 18, 64, -105, 123, -159, 211, 247, 307, -342, -378, 415, 459, -479, -530, -559, 626, -634, 701, -713, -776, -802, -844, -900, 907, -949, 1020, 1044, 1067, 1141, -1180, 1187, 1238, -1267, 1312, 1364, 1386, 1446, 1460, -1505, -1569, 1592, 1632, -1679, -1714, -1750, -1776, 1841, 1890, -1930, -1958, -1985, -2025 },
    { -10, -44, -93, 139, -164, 232, -271, 301, -327, 359, 424, 452, -492, -527, 578, -609, -660, 687, 733, 750, -802, 861, -892, -924, 976, 1013, -1046, 1065, 1103, -1145, -1205, -1233, 1266, 1308, 1358, -1383, -1442, 1486, 1534, -1548, 1578, -1633, -1660, -1711, 1742, 1795, 1851, -1878, 1907, 1937, -1998, -2017 } };
static struct { float line[STRINGS][STRING], ago[AGO], in[FRAMES], low[STRINGS]; int at, ring, last; long when; const char *to; } g_roll;
/* Many guns at once would drive the game's limiter so hard that it can be heard on every other sound. Their loudness together
 * is followed from block to block, and so is that of the loudest one; together they get no louder than
 * that one, or than CROWD. A gun on its own is left alone. Their echo has a limit of its own. */
#define CROWD 0.2f
#define ECHOES 0.07f
static float follow(float was, float now) { return now > was ? was + 0.3f * (now - was) : now + 0.98f * (was - now); } /* 15 ms up, 260 ms down */
static struct { float now, top, loudness, loudest, gain, from, wet, echo, dry; } g_crowd = { 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f };
static void roll(int index)
{
    static const int length[STRINGS] = { 2287, 3469, 4909, 6553 };
    static const float keep[STRINGS] = { 0.8328f, 0.7577f, 0.6753f, 0.5921f }; /* 10^(-3 length / 1.8 s) */
    const int again = index < g_roll.last; /* voices take their turns from the highest number down */
    g_roll.last = index;
    if (again) return;
    g_crowd.loudness = follow(g_crowd.loudness, root(g_crowd.now / (float)FRAMES));
    g_crowd.loudest = follow(g_crowd.loudest, root(g_crowd.top / (float)FRAMES));
    g_crowd.echo = follow(g_crowd.echo, root(g_crowd.wet / (float)FRAMES));
    g_crowd.dry = g_crowd.dry + 0.25f * ((g_crowd.echo > ECHOES ? ECHOES / g_crowd.echo : 1.0f) - g_crowd.dry);
    g_crowd.now = g_crowd.top = g_crowd.wet = 0.0f;
    g_crowd.from = g_crowd.gain;
    const float limit = 1.15f * g_crowd.loudest > CROWD ? 1.15f * g_crowd.loudest : CROWD;
    g_crowd.gain = g_crowd.loudness > limit ? limit / g_crowd.loudness : 1.0f;
    if (!g_value[DISTANT] && g_roll.ring) { memset(&g_roll, 0, sizeof g_roll); g_roll.last = index; } /* switched off while it rang */
    if (!g_roll.ring) return;
    long now[2];
    clock_gettime(1, now);
    const long ms = now[0] * 1000 + now[1] / 1000000;
    if (ms - g_roll.when > 500) { memset(&g_roll, 0, sizeof g_roll); g_roll.last = index; return; } /* the game was paused */
    g_roll.when = ms;
    g_roll.ring--;
    float *const front = g_roll.to && *(const int *)(g_roll.to + 0x30) >= 2 ? *(float *const *)(g_roll.to + 0x1988) : 0;
    if (!front) return;
    float bits[2][FRAMES];
    memset(bits, 0, sizeof bits);
    for (int i = 0; i < FRAMES; i++) { g_roll.ago[(g_roll.at + i) & (AGO - 1)] = g_roll.in[i]; g_roll.in[i] = 0.0f; }
    for (int side = 0; side < 2; side++) for (int k = 0; k < BITS; k++) {
        const int t = k_bits[side][k], from = g_roll.at - (t < 0 ? -t - 1 : t);
        const float g = t < 0 ? -0.13868f : 0.13868f; /* 1 / root 52 */
        for (int i = 0; i < FRAMES; i++) bits[side][i] += g * g_roll.ago[(from + i) & (AGO - 1)];
    }
    for (int i = 0; i < FRAMES; i++) {
        const int at = (g_roll.at + i) & (STRING - 1);
        float x[STRINGS], sum = 0.0f;
        for (int k = 0; k < STRINGS; k++) {
            const float old = g_roll.line[k][(at - length[k]) & (STRING - 1)];
            g_roll.low[k] += 0.35f * (old - g_roll.low[k]) + 1e-20f; /* 3.3 kHz */
            x[k] = g_roll.low[k] * keep[k];
            sum += x[k];
        }
        for (int k = 0; k < STRINGS; k++) g_roll.line[k][at] = bits[k & 1][i] * (k & 2 ? -0.7f : 0.7f) + x[k] - 0.5f * sum;
        front[i] += x[0] + x[2]; front[FRAMES + i] += x[1] + x[3];
    }
    g_roll.at = (g_roll.at + FRAMES) & (STRING - 1);
}
static float glide(float *was, float to, int fresh) { if (fresh) *was = to; const float from = *was; *was = from + (to - from) * 0.25f; return from; }
static void from_afar(char *voice, float *mix, int channels, int index, const struct source *of, int kind)
{
    struct slot *const s = slot_for(index, of->play);
    const int fresh = s->gain < 0.0f;
    const int strength = kind == CLATTER ? 1 : g_value[DISTANT];
    const float meters = effective(of->meters, strength);
    const char *sends = voice + 0x38;
    const u32 count = *(const u32 *)(voice + 0x18b8);
    float left = 0.0f, right = 0.0f, muffled_left = 0.0f, muffled_right = 0.0f;
    if (count > 4) { send_levels(sends, &left, &right); send_levels(sends + 4 * 0x310, &muffled_left, &muffled_right); }
    const float clear = left + right, muffled = muffled_left + muffled_right, blocked = clear + muffled > 0.0001f ? clamp(muffled / (clear + muffled), 0.0f, 1.0f) : 0.0f;
    left += muffled_left; right += muffled_right;
    /* loudness, straight from the last value to the new one */
    float loud = of->level * (1.0f - 0.3f * blocked);
    if (strength > 1) loud *= clamp(exp_2(0.3f * log_2(along(k_tone, effective(of->meters, 1)) / along(k_tone, meters))), 1.0f, 1.6f); /* what the tone takes */
    if (fresh) s->gain = loud;
    const float from = s->gain, step = (loud - from) / (float)FRAMES;
    s->gain = loud;
    for (int c = 0; c < channels; c++) for (int i = 0; i < FRAMES; i++) mix[c * FRAMES + i] *= from + step * (float)(i + 1);
    /* tone: the air takes the highs, a wall more of them; the far recordings have lost some already */
    float hertz = along(k_tone, meters) * (kind == FAR ? 1.7f : 1.0f) * (1.0f - 0.7f * blocked);
    hertz = glide(&s->tone, hertz, fresh);
    const float body = along(k_punch, meters) * (kind == FAR ? 0.5f : 1.0f);
    for (int c = 0; c < channels && c < 2; c++) {
        if (kind != CLATTER) punch(mix + c * FRAMES, &s->punch[c], body);
        low_pass(mix + c * FRAMES, &s->low[c], hertz);
    }
    if (count <= 4) return;
    float mono[FRAMES];
    for (int i = 0; i < FRAMES; i++) mono[i] = channels > 1 ? 0.5f * (mix[i] + mix[FRAMES + i]) : mix[i];
    const float level = root(left * left + right * right);
    float sum = 0.0f;
    for (int i = 0; i < FRAMES; i++) sum += mono[i] * mono[i];
    sum *= level * level;
    g_crowd.now += sum;
    if (sum > g_crowd.top) g_crowd.top = sum;
    for (int i = 0; i < FRAMES; i++) {
        const float g = g_crowd.from + (g_crowd.gain - g_crowd.from) * (float)(i + 1) * (1.0f / (float)FRAMES);
        mono[i] *= g;
        for (int c = 0; c < channels; c++) mix[c * FRAMES + i] *= g;
    }
    /* echo: more of it from farther away */
    if (kind == CLATTER || !bus(sends, 2)) return;
    const float more = 0.35f * along(k_echo, meters) * (kind == FAR ? 0.7f : 1.0f) * (1.0f + 0.12f * (float)(strength - 1)) * (1.0f + 0.5f * blocked) * level;
    g_crowd.wet += level > 0.0f ? sum * (more / level) * (more / level) : 0.0f;
    if (more * g_crowd.dry < 0.0005f) return;
    for (int i = 0; i < FRAMES; i++) g_roll.in[i] += more * g_crowd.dry * mono[i];
    if (!g_roll.ring) { long now[2]; clock_gettime(1, now); g_roll.when = now[0] * 1000 + now[1] / 1000000; }
    g_roll.ring = 480; /* 2.6 s */
    g_roll.to = *(const char *const *)sends;
}
/* `mix` already has the loudness of the footstep, distance and all; the clip gets the same, from `before` to `volume`. */
static void rattle(float *mix, int channels, int index, u32 play, float before, float volume)
{
    static int last = -1;
    const int kinds = __atomic_load_n(&g_clips, __ATOMIC_ACQUIRE);
    if (!kinds) return;
    struct slot *const s = slot_for(index, play);
    if (s->gain < 0.0f) { /* a new step */
        const int kind = (int)(chance() % (u32)kinds), from = g_clip_from[kind], count = g_clip_to[kind] - from;
        s->clip = from + (int)(chance() % (u32)count);
        if (s->clip == last && count > 1) s->clip = from + (s->clip - from + 1) % count;
        last = s->clip;
        s->pace = 44100.0f / 48000.0f * (0.93f + 0.14f * (float)(chance() & 1023) / 1023.0f);
        s->much = 0.75f + 0.45f * (float)(chance() & 1023) / 1023.0f;
        s->at = -44.1f * (15.0f + 30.0f * (float)(chance() & 1023) / 1023.0f); /* 15 to 45 ms after the foot */
        s->gain = 0.0f;
    }
    const short *const pcm = g_clip[s->clip].pcm;
    const float gain = g_clip[s->clip].gain * s->much, end = (float)(g_clip[s->clip].count - 3);
    for (int i = 0; i < FRAMES; i++, s->at += s->pace) {
        if (s->at < 1.0f) continue;
        if (s->at >= end) return;
        const int k = (int)s->at;
        const float t = s->at - (float)k, a = pcm[k - 1], b = pcm[k], c = pcm[k + 1], d = pcm[k + 2];
        const float v = b + 0.5f * t * (c - a + t * (2.0f * a - 5.0f * b + 4.0f * c - d + t * (3.0f * (b - c) + d - a)));
        const float g = gain * (before + (volume - before) * (float)(i + 1) / (float)FRAMES);
        for (int c2 = 0; c2 < channels && c2 < 2; c2++) mix[c2 * FRAMES + i] += g * v;
    }
}
__attribute__((visibility("hidden"))) void shape_voice(char *voice)
{
    const float volume = *(const float *)(voice + 0x19f4), before = *(const float *)(voice + 0x19f8);
    const int channels = *(const int *)(voice + 0x30), index = *(const int *)(voice + 0x10);
    float *mix = *(float **)(voice + 0x1988);
    if (channels < 1 || channels > 8 || !mix || index < 0 || index > 255) return;
    /* Only the game's own sound voices are numbered; they are told by who hears of their finished packets. Voice chat keeps
     * a source running all the time, silent but at a steady -1, that has no number and so would pass for voice 0: it ran
     * through that voice's filters between any two blocks, a click 187.5 times a second, and rolled the echo twice a block. */
    if (*(const char *const *)(voice + 0x20) != g_base + 0xe76a10) return;
    roll(index);
    const struct source *const of = &g_sources[index];
    const int kind = __atomic_load_n(&of->kind, __ATOMIC_ACQUIRE);
    if (kind == NOT_GUN) return;
    if (kind == STEP) { rattle(mix, channels, index, of->play, before, volume); return; }
    if (volume > 1.0f || before > 1.0f) bend(mix, FRAMES * channels);
    if (kind == MINE) return;
    from_afar(voice, mix, channels, index, of, kind);
}
/* How long a shot takes to get here, in ms; the game asks for every sound that starts, but leaves out waits up to a tenth of a
 * second. Guns get theirs from 20 ms on. */
__attribute__((visibility("hidden"))) int sound_delay(u32 tag, float milliseconds)
{
    const int gun = is_gun_sound(tag & 0xffff) || g_other[tag & 0xffff] == FOLEY;
    if (g_other[tag & 0xffff] == CRACK) return 0;
    if (!gun || !g_value[DISTANT]) return milliseconds > 100.0f ? (int)milliseconds : 0;
    return (int)(milliseconds * 0.99125f); /* to 343 m/s */
}
/* ---- Aim Style: Halo CE's look speed-up and aim assist, written over the loaded map's own numbers ----
 * The stick's response curve is the same in both games. CE's numbers are from its a30.map and bloodgulch.map. A CE weapon
 * helps fully up to half its range. Weapons CE did not have get longer and wider help in the proportion of the assault
 * rifle's; turrets, vehicles, blades and the lock-on launchers' lock keep their own. */
#define DEG 0.01745329252f
#define CE_PEG 0.85f /* only Halo CE's numbers have it: tells whether the loaded map has been changed */
static struct { float *at, was; } g_saved[512];
static int g_saves;
/* The game makes most of a loaded map's numbers read-only. The page is opened and left open: everything else only reads it,
 * and the game sets the access again itself whenever it loads a map there. 16 KB suits phones with 4 KB pages too. */
static int store_number(float *at, float value)
{
    if (mprotect((void *)((u64)at & ~0x3fffull), 0x4000, 3)) return 0; /* PROT_READ|PROT_WRITE */
    __atomic_store((u32 *)at, (u32 *)&value, __ATOMIC_RELAXED);
    return 1;
}
static int set_number(float *at, float value)
{
    if (g_saves >= 512) return 0;
    const float was = *at;
    if (!store_number(at, value)) return 0;
    g_saved[g_saves].at = at; g_saved[g_saves++].was = was;
    return 1;
}
static void ce_weapon(char *weapon)
{
    static const struct { u8 type; float angle, range, slow_angle, slow_range; } k[] = {
        { 5, 3, 30, 6, 30 }, { 6, 5, 20, 12, 20 }, { 7, 6, 25, 12, 25 }, { 10, 5, 25, 12, 25 }, { 13, 6, 15, 12, 15 },
        { 14, 1, 35, 2, 35 }, { 15, 1, 35, 2, 35 }, { 16, 6, 25, 12, 25 }, { 20, 0, 0, 12, 35 } };
    const int type = barrel_type(weapon);
    float *a = (float *)(weapon + 0x348); /* angle, range, full range of bullet help; the same of the slow-down */
    int i = 0;
    while (i < (int)(sizeof k / sizeof *k) && k[i].type != type) i++;
    if (i < (int)(sizeof k / sizeof *k)) {
        if (k[i].range > 0.0f) { set_number(a, k[i].angle * DEG); set_number(a + 1, k[i].range); set_number(a + 2, k[i].range * 0.5f); }
        set_number(a + 3, k[i].slow_angle * DEG); set_number(a + 4, k[i].slow_range); set_number(a + 5, k[i].slow_range * 0.5f);
    } else if (type == 8 || type == 9 || type == 11 || type == 12 || type == 17 || type == 18 || type == 22) {
        set_number(a, a[0] * 1.2f); set_number(a + 1, a[1] * (25.0f / 15.0f)); set_number(a + 2, a[2] * (25.0f / 15.0f));
        set_number(a + 3, a[3] * 1.2f); set_number(a + 4, a[4] * 1.25f); set_number(a + 5, a[5] * 1.25f);
    } else return;
    const u32 barrels = *(const u32 *)(weapon + 0x45c);
    for (u32 b = 0; b < barrels && b < 4; b++) { /* no slower turning while firing */
        float *cap = (float *)(tag_memory(*(const u32 *)(weapon + 0x460)) + 0x134 * b + 0x48);
        if (cap[0] != 0.0f) set_number(cap, 0.0f);
        if (cap[1] != 0.0f) set_number(cap + 1, 0.0f);
    }
}
/* Runs on the game's thread every frame, before a player's aim is worked out from the next input. */
static void aim_style(void)
{
    static u32 seen; static int globals_tag = -1; static float *far;
    const u32 *header = *(const u32 *const *)(g_base + 0x142d978); /* groups: count, address; tags: count, address */
    const u32 key = map_key();
    if (!key || !header || header[2] > 0x10000u) return;
    const char *instances = *(const char *const *)(g_base + 0x142d980), *groups = tag_memory(header[1]);
    if (!instances) return;
#define GROUP(i) (*(const unsigned short *)(instances + (u64)(i) * 8) < header[0] ? \
    *(const u32 *)(groups + (u64)*(const unsigned short *)(instances + (u64)(i) * 8) * 16) : 0)
    if (key != seen) { /* a new map */
        globals_tag = -1;
        int classes = -1;
        far = 0;
        for (u32 i = 0; i < header[2] && (globals_tag < 0 || classes < 0); i++) {
            const u32 group = GROUP(i);
            if (group == 0x6d617467u) globals_tag = (int)i; /* matg */
            if (group == 0x736e636cu) classes = (int)i; /* sncl */
        }
        char *c = classes < 0 ? 0 : (char *)tag_get((u32)classes);
        if (c && *(const int *)c > 15 && *(const u32 *)(c + 4)) {
            far = (float *)(tag_memory(*(const u32 *)(c + 4)) + 0x98 * 15 + 0x40);
            if (*far != 70.0f && *far != FAR_RANGE) far = 0;
        }
        g_classes = classes;
        seen = key;
    }
    const float range = g_value[DISTANT] ? FAR_RANGE : 70.0f; /* how far shots are heard */
    if (far && *far != range && !store_number(far, range)) far = 0;
    const char *globals = globals_tag < 0 ? 0 : tag_get((u32)globals_tag);
    if (!globals || !*(const u32 *)(globals + 0x104) || !*(const u32 *)(globals + 0x108)) return;
    float *control = (float *)tag_memory(*(const u32 *)(globals + 0x108));
    const int applied = control[0x48 / 4] == CE_PEG;
    if (applied == g_value[AIM]) return;
    if (applied) { /* put the map's own numbers back, the speed-up's mark last */
        while (g_saves > 0) { g_saves--; store_number(g_saved[g_saves].at, g_saved[g_saves].was); }
        return;
    }
    static int refused, proven;
    if (refused || !(control[0x4c / 4] > 0.0f)) return;
    /* The first time after a start, the file says Halo 3 until this has worked: a crash here cannot come back every start. */
    if (!proven) { __atomic_or_fetch(&g_trying, 1 << AIM, __ATOMIC_RELAXED); save(); }
    g_saves = 0;
    if (!set_number(control + 0x48 / 4, CE_PEG)) {
        refused = 1; __atomic_and_fetch(&g_trying, ~(1 << AIM), __ATOMIC_RELAXED); g_value[AIM] = 0; save();
        __android_log_write(5, "Halo3Tuning", "Aim Style: the map's numbers cannot be changed");
        return;
    }
    set_number(control + 0x4c / 4, 1.0f); set_number(control + 0x50 / 4, 3.0f); /* sideways: up to 3x over a second */
    set_number(control + 0x58 / 4, 1.0f);                                       /* up and down: none */
    set_number(control, 0.6f); set_number(control + 1, 0.7f); set_number(control + 2, 0.5f);
    for (u32 i = 0; i < header[2]; i++) if (GROUP(i) == 0x77656170u) { /* weap */
        char *weapon = (char *)tag_get(i);
        if (weapon) ce_weapon(weapon);
    }
#undef GROUP
    if (!proven) { proven = 1; __atomic_and_fetch(&g_trying, ~(1 << AIM), __ATOMIC_RELAXED); save(); }
}
/* ---- the flashlight ----
 * The game draws it as a "simple light": every frame each view fills a list of up to 16 cones of light, and its shaders add
 * them up on everything in sight. When it comes to the player's own flashlight, which it has just put exactly at the frame's
 * camera, ours go into the list instead: a flood from the helmet and a spotlight from the gun. Nothing of the map changes. */
enum { NOT_ONE, OTHERS, OWN };
static float dot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static int unit(float *v)
{
    const float n = root(dot(v, v));
    if (!(n > 1e-4f && n < 1e4f)) return 0;
    for (int i = 0; i < 3; i++) v[i] /= n;
    return 1;
}
/* A flashlight by its numbers in the map: the Chief's, as its owner sees it (OWN), or anybody else's, a marine's gun light too. */
static int is_flashlight(const char *light)
{
    const float *f = (const float *)light;
    const u32 flags = *(const u32 *)light;
    if (*(const short *)(light + 4) != 1 || !(f[3] > 0.099f && f[3] < 0.101f)) return NOT_ONE;
    if (f[2] == 7.0f && f[5] > 1.04f && f[5] < 1.05f && f[28] == 6.0f) return (flags & 0x84) == 0x84 ? OWN : OTHERS;
    return f[2] == 8.0f && f[5] > 0.87f && f[5] < 0.88f && f[28] == 1.0f ? OTHERS : NOT_ONE;
}
/* Which of their two lights each player on this device has asked for. The game itself only knows whether any is on. */
enum { HELMET = 1, GUN = 2 };
static volatile int g_mode[4] = { HELMET, HELMET, HELMET, HELMET };
static volatile int g_hand[4] = { -1, -1, -1, -1 }; /* the gun in their hands */
static struct held { double seen, dark; float aim[3], rest[3], last[3], steady, helmet, spot, power, close, beam; int falling, gun, started; } g_held[4];
static double now(void) { long t[2] = { 0, 0 }; clock_gettime(1, t); return (double)t[0] + (double)t[1] * 1e-9; } /* CLOCK_MONOTONIC */

/* The gun's light: 3700 K, slightly to the rosy side of a glowing wire's color, as an eye used to 5000 K sees it; of brightness 1 */
static const float k_warm[3] = { 1.3208f, 0.9365f, 0.6908f };
/* A cone of light: how bright, how far (3.05 m units), the size of its source, the cosine of its half angle, how sharply it
 * gathers in the middle. */
struct cone { float bright, reach, size, edge, gather; };
static const struct cone k_flood = { 4.5f, 12.0f, 6.0f, 0.819152f, 1.0f }; /* 70 degrees */
static const struct cone k_core = { 220.0f, 34.0f, 28.0f, 0.995227f, 1.2f }; /* 11.2 degrees */
/* The source is small here, so this one brightens with the square of closeness right up to the gun. */
static const struct cone k_spill = { 24.0f, 26.0f, 3.2f, 0.970296f, 2.0f }; /* 28 degrees */
/* The bright middle's share of the same, on top of k_core and gone by 12 m so that the far end stays as it is. */
static const struct cone k_close = { 32.0f, 4.0f, 1.6f, 0.995227f, 1.2f }; /* with k_spill, 34 at 1 m, 25 at 3 m and 17 at 5 m, where k_core has 8 */
#define LIST_COUNT 0x1044
#define LIST_FIRST 0x1098
static int add_cone(char *list, const float *at, const float *ahead, const struct cone *k, float scale, const float *tint)
{
    int *count = (int *)(list + LIST_COUNT);
    if (*count < 0 || *count > 15) return 0;
    float *e = (float *)(list + LIST_FIRST + 80 * (u64)(*count)++);
    const float far = k->reach * k->reach;
    for (int i = 0; i < 3; i++) { e[i] = at[i]; e[4 + i] = -ahead[i]; e[8 + i] = tint[i] * k->bright * scale / k->size; }
    e[3] = k->size; e[7] = 0.0f; e[11] = k->gather;
    e[12] = k->size * (k->size + far) / far; e[13] = 1.0f / (1.0f - k->edge); e[14] = -k->size / far; e[15] = -e[13] * k->edge;
    e[16] = far;
    return 1;
}
#define FIRST_PERSON 0x128cfd0
/* The barrel of the gun in a player's hands and the light on it, from the first-person model as it is posed for this frame, so
 * they follow the gun through reloads, melees and all. Both relative to the eye: ahead, left, up. */
static int find_barrel(int gun, float *barrel, float *at)
{
    char *const *users = ((char *const *(*)(void *))(g_base + 0x122f41c))(g_base + FIRST_PERSON);
    const char *user = 0;
    for (int i = 0; users && *users && gun != -1 && i < 4 && !user; i++) {
        const char *u = *users + 0x2430 * i;
        if (*(const int *)(u + 0x3c) == gun || *(const int *)(u + 0x11f8) == gun) user = u;
    }
    if (!user) return 0;
    struct { int words[64]; } marker;
    memset(&marker, 0, sizeof marker);
    /* the muzzle; the game will not look a light's place up in this model */
    if (!(((int (*)(int, int, void *, int))(g_base + 0xa037b8))(gun, 0xca, &marker, 1) & 0xffff)) return 0;
    const float *m = (const float *)&marker.words[14] + 1, *eye = (const float *)(user + 0x23f4); /* ahead, left, up, position */
    float off[3];
    for (int i = 0; i < 3; i++) off[i] = m[9 + i] - eye[9 + i];
    for (int i = 0; i < 3; i++) { barrel[i] = dot(m, eye + 3 * i); at[i] = dot(off, eye + 3 * i); }
    return unit(barrel) && dot(at, at) < 4.0f;
}
/* How far below the middle of the view the reticle is, as a slope: the camera looks a little above where the player aims, by an
 * amount that goes with the field of view and zoom. The same number the game draws the reticle by. */
#define OBSERVERS 0x128ca18
static float reticle_drop(int player)
{
    char *const *observers = ((char *const *(*)(void *))(g_base + 0x122f41c))(g_base + OBSERVERS);
    const float drop = observers && *observers ? *(const float *)(*observers + 0x3d0 * player + 0x180) : 0.1f;
    return drop >= 0.0f && drop < 0.6f ? drop : 0.1f;
}
/* Turns v by the shortest turn that takes `from` to `to`. */
static void turn(const float *from, const float *to, const float *v, float *out)
{
    const float w[3] = { from[1] * to[2] - from[2] * to[1], from[2] * to[0] - from[0] * to[2], from[0] * to[1] - from[1] * to[0] };
    const float c = dot(from, to), k = c > -0.99f ? dot(w, v) / (1.0f + c) : 0.0f;
    out[0] = v[0] * c + w[1] * v[2] - w[2] * v[1] + w[0] * k;
    out[1] = v[1] * c + w[2] * v[0] - w[0] * v[2] + w[1] * k;
    out[2] = v[2] * c + w[0] * v[1] - w[1] * v[0] + w[2] * k;
}
/* Where the spotlight is and points, relative to the eye. It is fixed to the gun: wherever the barrel turns, it turns. Guns are
 * not held quite straight, so it is set, as a real one would be, to meet the reticle 24 m out while the gun is at rest;
 * what that pose is, it learns whenever the barrel has been still for a moment near straight ahead. */
static void point_spot(struct held *h, int gun, float drop, float dt, float *at, float *ahead)
{
    float barrel[3] = { 1.0f, 0.0f, 0.0f };
    at[0] = 0.15f; at[1] = -0.07f; at[2] = -0.05f; /* without a gun to be found: beside the eyes, at the crosshair */
    const int found = find_barrel(gun, barrel, at);
    if (!found) for (int i = 0; i < 3 && h->started; i++) barrel[i] = h->rest[i];
    const int near = barrel[0] > 0.9f; /* 26 degrees */
    if (!h->started || h->gun != gun) {
        for (int i = 0; i < 3; i++) { h->rest[i] = near ? barrel[i] : i ? 0.0f : 1.0f; h->last[i] = barrel[i]; }
        h->steady = 0.0f;
        h->started = 1;
        h->gun = gun;
    }
    if (dt > 0.0f) {
        const float moved = 1.0f - dot(barrel, h->last); /* half the angle squared: 10 degrees a second is still */
        h->steady = near && moved < 0.0152f * dt * dt + 1e-6f ? h->steady + dt : 0.0f;
        for (int i = 0; i < 3; i++) h->last[i] = barrel[i];
        if (found && h->steady > 0.5f) for (int i = 0; i < 3; i++) h->rest[i] += (barrel[i] - h->rest[i]) * (dt / (0.3f + dt));
        if (!unit(h->rest)) { h->rest[0] = 1.0f; h->rest[1] = h->rest[2] = 0.0f; }
    }
    float target[3] = { 8.0f - at[0], -at[1], -8.0f * drop - at[2] };
    unit(target);
    turn(h->rest, target, barrel, ahead);
    if (!unit(ahead)) for (int i = 0; i < 3; i++) ahead[i] = target[i];
}
/* One step of a light's brightness towards what is asked. The game takes 0.2 s to light it and 0.8 s to put it out, in steps of
 * a tick; ours takes about 0.1 and 0.25, smoothly. `power`: how far on the game has it. */
static float fade(float level, float power, int falling, int wanted, float dt)
{
    float to = !wanted ? 0.0f : falling ? 1.0f - (1.0f - power) * 3.0f : power * 2.0f;
    to = to < 0.0f ? 0.0f : to > 1.0f ? 1.0f : to;
    return level + (to - level) * (dt / ((wanted ? 0.025f : 0.07f) + dt));
}
/* ---- how bright it is around the player ----
 * The light the level's lightmaps cast on them, which the game keeps for whatever they are part of (themselves, or the vehicle
 * they ride) to draw it by. It is in the same units as the lights, and no flashlight is in it. In Sierra 117 caves are under
 * 0.1, shade is 0.2 to 0.5 and sunlight 2 to 3. Negative when not known. */
#define OBJECTS 0x12d5f90
#define RENDER_STATE_OF 0x12d5f30 /* by object */
#define RENDER_STATES 0x12f4e38
static const char *object_memory(const char *headers, int object) { return tag_memory(*(const u32 *)(headers + (u64)(object & 0xffff) * 16 + 12)); }
static float light_around(int object)
{
    const char *(*const local)(void *) = (const char *(*)(void *))(g_base + 0x122f41c);
    const char *objects = *(const char *const *)local(g_base + OBJECTS), *of = *(const char *const *)local(g_base + RENDER_STATE_OF);
    const char *states = *(const char *const *)local(g_base + RENDER_STATES);
    if (object == -1 || !objects || !of || !states) return -1.0f;
    const char *headers = *(const char *const *)(objects + 0x48);
    if (!headers) return -1.0f;
    for (int i = 0; ; i++) { /* up to what carries them */
        if (i == 8 || !*(const u32 *)(headers + (u64)(object & 0xffff) * 16 + 12)) return -1.0f;
        const int above = *(const int *)(object_memory(headers, object) + 0x10);
        if (above == -1) break;
        object = above;
    }
    const int index = *(const int *)(of + (u64)(object & 0xffff) * 4);
    const char *all = *(const char *const *)(states + 0x48);
    if (index == -1 || (index & 0xffff) >= 2048 || !all) return -1.0f;
    const char *state = all + (u64)(index & 0xffff) * 0x4d8;
    if (*(const int *)(state + 8) != object || !state[3]) return -1.0f;
    const float v = 0.2126f * *(const float *)(state + 0x268) + 0.7152f * *(const float *)(state + 0x2f8) + 0.0722f * *(const float *)(state + 0x388);
    return v >= 0.0f && v < 1000.0f ? v : -1.0f;
}
/* The brighter it is, the less a flashlight shows. `close` is for what it does near the gun, `beam` for its plain beam, which
 * only sunlight drowns. In full sun a faint hotspot is left. */
static float cube_fall(float x, float half, float least) { const float q = x / half, v = 1.0f / (1.0f + q * q * q); return root(root(v > least ? v : least)); } /* the roots: a quarter as many stops */
#define EYES 0.18f /* seconds; most of the way in half a second */
static void dim(struct held *h, int object, float dt, int fresh)
{
    const float v = light_around(object);
    if (!(h->close > 0.0f)) { h->close = h->beam = 1.0f; fresh = 1; }
    if (v < 0.0f) return; /* as it was */
    const float k = fresh ? 1.0f : dt / (EYES + dt);
    h->close += (cube_fall(v, 0.35f, 0.003f) - h->close) * k;
    h->beam += (cube_fall(v, 1.1f, 0.15f) - h->beam) * k;
}
/* Whose screen a list of lights is for: it is a part of that player's view. -1: another list. */
static int viewer(const char *list)
{
    enum { VIEW = 0x22d8e40, LIGHTS = 0xc00, USER = 0x2a04 };
    const char *const view = *(const char *const *)(g_base + VIEW);
    if (!view || list != view + LIGHTS) return -1;
    const int user = *(const int *)(view + USER);
    return user >= 0 && user < 4 ? user : -1;
}
#define LAG 0.045f          /* seconds */
#define LAG_COS 0.99813480f /* the helmet's beam is never more than 3.5 degrees behind the eyes */
#define LAG_SIN 0.06104854f
/* In place of the game's own entry in a view's list. Returns 1 when it has been taken care of. */
__attribute__((visibility("hidden"))) int simple_light(const char *light, const char *definition, char *list, float scale)
{
    static int shown;
    if (g_value[FLASH] != 1) return 0;
    const int kind = is_flashlight(definition);
    if (kind == NOT_ONE) return 0;
    if (!(g_trying >> FLASH & 1) && !shown) { __atomic_or_fetch(&g_trying, 1 << FLASH, __ATOMIC_RELAXED); save(); }
    if (shown < 30 && ++shown == 30) { __atomic_and_fetch(&g_trying, ~(1 << FLASH), __ATOMIC_RELAXED); save(); }
    const float *f = (const float *)definition, *color = (const float *)(light + 0xcc), *at = (const float *)(light + 0x7c);
    float ahead[3], up[3], left[3];
    for (int i = 0; i < 3; i++) { ahead[i] = ((const float *)(light + 0xa4))[i]; up[i] = ((const float *)(light + 0xb0))[i]; }
    if (!unit(ahead)) return 0;
    const float bright = 0.2126f * color[0] + 0.7152f * color[1] + 0.0722f * color[2];
    if (kind == OTHERS) { /* a helmet's stays the game's own; a marine's gun light only gets the color */
        if (f[2] == 7.0f) return 0;
        const struct cone k = { bright, f[2], f[28], 0.9063078f, 1.0f };
        return add_cone(list, at, ahead, &k, scale, k_warm);
    }
    const float lean = dot(up, ahead);
    for (int i = 0; i < 3; i++) up[i] -= ahead[i] * lean;
    if (!unit(up)) return 0;
    left[0] = up[1] * ahead[2] - up[2] * ahead[1]; left[1] = up[2] * ahead[0] - up[0] * ahead[2]; left[2] = up[0] * ahead[1] - up[1] * ahead[0];
    const int owner = *(const int *)(light + 0x44), whose_view = viewer(list); /* nobody sees another's own light */
    int player = whose_view < 0 ? 0 : whose_view;
    for (int i = 0; whose_view < 0 && i < 4; i++) if (owner != -1 && g_own[i][0] == owner) player = i;
    struct held *h = &g_held[player];
    const double time = now();
    float dt = (float)(time - h->seen);
    const int fresh = !(dt >= 0.0f && dt < 0.25f) || dot(h->aim, ahead) < 0.7f; /* just switched on, or the view jumped */
    if (!(dt >= 0.0f && dt < 0.25f)) { h->helmet = h->spot = h->power = 0.0f; h->falling = 0; dt = 0.0f; }
    h->seen = time;
    float power = *(const float *)(light + 0xc8);
    power = power > 1.0f ? 1.0f : power > 0.0f ? power : 0.0f;
    if (power != h->power) h->falling = power < h->power;
    h->power = power;
    const int mode = g_mode[player];
    dim(h, owner, dt, !(h->spot > 0.004f)); /* at once while the light is off */
    h->helmet = fade(h->helmet, power, h->falling, mode & HELMET, dt);
    h->spot = fade(h->spot, power, h->falling, mode & GUN, dt);
    /* The game has it on and nothing of ours shows, for whatever reason: then its own. */
    if (h->falling || power < 0.5f || h->helmet > 0.1f || h->spot > 0.1f) h->dark = 0.0;
    else if (!(h->dark > 0.0)) h->dark = time;
    else if (time - h->dark > 0.5) return 0;
    /* The helmet follows the eyes a moment late. */
    float aim[3], side[3];
    for (int i = 0; i < 3; i++) aim[i] = fresh ? ahead[i] : h->aim[i] + (ahead[i] - h->aim[i]) * (dt / (LAG + dt));
    if (!unit(aim)) for (int i = 0; i < 3; i++) aim[i] = ahead[i];
    const float along = dot(aim, ahead);
    if (along < LAG_COS) {
        for (int i = 0; i < 3; i++) side[i] = aim[i] - ahead[i] * along;
        if (unit(side)) for (int i = 0; i < 3; i++) aim[i] = ahead[i] * LAG_COS + side[i] * LAG_SIN;
    }
    for (int i = 0; i < 3; i++) h->aim[i] = aim[i];
    if (h->helmet > 0.004f) { /* in the color the game gives its own */
        float tint[3];
        for (int i = 0; i < 3; i++) tint[i] = bright > 1e-4f && bright < 1e4f ? color[i] / bright : 1.0f;
        add_cone(list, at, aim, &k_flood, scale * h->helmet, tint);
    }
    if (h->spot > 0.004f) {
        float place[3], way[3], where[3], out[3];
        point_spot(h, g_hand[player], reticle_drop(player), dt, place, way);
        for (int i = 0; i < 3; i++) {
            where[i] = at[i] + ahead[i] * place[0] + left[i] * place[1] + up[i] * place[2];
            out[i] = ahead[i] * way[0] + left[i] * way[1] + up[i] * way[2];
        }
        add_cone(list, where, out, &k_core, scale * h->spot * h->beam, k_warm);
        add_cone(list, where, out, &k_spill, scale * h->spot * h->close, k_warm);
        add_cone(list, where, out, &k_close, scale * h->spot * h->close, k_warm);
    }
    return 1;
}
enum { SHOTGUN_KIND = 13 }; /* its kill type; the rifle has its own test */
static int has_light(u32 tag, const char *weapon)
{
    return weapon && (is_rifle(tag) || barrel_type(weapon) == SHOTGUN_KIND);
}
/* The flashlight button: a tap turns the helmet's light on or off, holding it the gun's, each without touching the other. A tap
 * counts when it is let go, so that holding does not touch the helmet. With no light on the gun in hand, holding is a tap too.
 * The game's own switch, which films and co-op share, turns over when the button goes down between one tick and the next.
 * It gets presses of our own, a tick long and a tick apart, only when the last light goes or the first comes.
 * `tick`: the game's time; u: the player's unit, or 0; `tag`, `weapon`: the tag of the gun in hand, or 0. */
#define HOLD_TIME 0.2
static void light_button(u32 player, int tick, u32 *flags, int unit_index, const char *u, u32 tag, const char *weapon)
{
    static struct { double pressed, acted; int unit, down, done, mode, sent, pulse, pulse_tick; } state[4];
    if (!u || !g_value[FLASH]) { state[player].unit = 0; g_mode[player] = HELMET; return; }
    const double time = now();
    const int fitted = has_light(tag, weapon), actual = *(const u32 *)(u + 0x174) >> 27 & 1, down = *flags >> 2 & 1;
    int mode = state[player].mode, wanted = -1;
    if (state[player].unit != unit_index) { /* a new life, or a loaded save */
        memset(&state[player], 0, sizeof state[0]);
        state[player].unit = unit_index;
        state[player].sent = actual;
        state[player].down = down;
        state[player].done = 1;
        state[player].acted = -10.0;
        state[player].pulse_tick = tick;
        mode = actual ? HELMET : 0;
    }
    if (down && !state[player].down) {
        state[player].pressed = time;
        state[player].done = 0;
    } else if (down && !state[player].done && time - state[player].pressed >= HOLD_TIME) {
        wanted = mode ^ (fitted ? GUN : HELMET);
    } else if (!down && state[player].down && !state[player].done) {
        wanted = mode ^ HELMET;
    }
    state[player].down = down;
    if (wanted >= 0) {
        mode = wanted;
        state[player].done = 1;
        state[player].acted = time;
    }
    /* the game's switch */
    *flags &= ~4u;
    if (state[player].pulse && tick != state[player].pulse_tick) { state[player].pulse = 0; state[player].pulse_tick = tick; } /* this tick without */
    if (!state[player].pulse && tick != state[player].pulse_tick && (mode != 0) != state[player].sent) {
        state[player].pulse = 1;
        state[player].pulse_tick = tick;
        state[player].sent = mode != 0;
    }
    if (state[player].pulse) *flags |= 4;
    else if (time - state[player].acted >= 1.0 && (mode != 0) == state[player].sent) { /* the game puts it out by itself too, in vehicles for one */
        state[player].sent = actual;
        if (!actual) mode = 0;
        else if (!mode) mode = HELMET;
    }
    state[player].mode = mode;
    g_mode[player] = fitted ? mode : mode & HELMET;
}
/* ---- sprint ----
 * A click of the crouch button (the left stick) while running forward, where the game itself does nothing with it. It travels
 * as the "up" signal, which every machine already gets with a player's movement and which does nothing for someone on foot;
 * there the player's speed is raised by it, for co-op, system link and films alike.
 * Pressing a stick in makes it dip or slip for a moment, so what counts is how it stood shortly before, and a short dip does
 * not end a sprint. */
#define SPRINT_SPEED 1.35f
#define SPRINT_VIEW 0.10f /* how much wider the view gets */
#define SPRINT_BOB 2.0f     /* how far the gun moves with each step, and how fast the steps come, next to running */
#define SPRINT_PACE 1.17f
#define SLIP 0.4          /* seconds */
/* The bob is an animation of 20 frames laid over whatever the gun is doing while its owner moves. The game sets its rate from
 * the stick and takes no strength above 1, so for more it is laid on again. Both only on this device's screen. For each local
 * player: first-person state, the strength to add, the rate (hook_bob, cap.s). */
__attribute__((visibility("hidden"))) float g_pace[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
/* A gun is not held out straight on the run. A long gun turns muzzle down and in, and both arms with it as one piece. The camera
 * is a joint of the same figure, so the arms are turned and not the whole. They turn about a point some way along the gun. A
 * pistol, or a gun in each hand, points at the ground from the wrists: arms turned that far would show where they end. A pistol's
 * arms go down only a little. Everything
 * here is in the figure's own space: ahead, left, up, in 3.05 m units. */
struct joint { float q[4], t[3], scale; };
static void q_mul(const float *a, const float *b, float *out)
{
    const float x = a[3] * b[0] + b[3] * a[0] + a[1] * b[2] - a[2] * b[1], y = a[3] * b[1] - a[0] * b[2] + b[3] * a[1] + a[2] * b[0];
    const float z = a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + b[3] * a[2], w = a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2];
    out[0] = x; out[1] = y; out[2] = z; out[3] = w;
}
static void q_turn(const float *q, const float *v, float *out)
{
    const float x = 2.0f * (q[1] * v[2] - q[2] * v[1]), y = 2.0f * (q[2] * v[0] - q[0] * v[2]), z = 2.0f * (q[0] * v[1] - q[1] * v[0]);
    const float a = v[0] + q[3] * x + q[1] * z - q[2] * y, b = v[1] + q[3] * y + q[2] * x - q[0] * z, c = v[2] + q[3] * z + q[0] * y - q[1] * x;
    out[0] = a; out[1] = b; out[2] = c;
}
static void q_about(int axis, float degrees, float *q) /* up to a quarter turn */
{
    const float h = degrees * 0.00872664626f, h2 = h * h;
    q[0] = q[1] = q[2] = 0.0f;
    q[axis] = h * (1.0f - h2 / 6.0f * (1.0f - h2 / 20.0f * (1.0f - h2 / 42.0f)));
    q[3] = 1.0f - h2 / 2.0f * (1.0f - h2 / 12.0f * (1.0f - h2 / 30.0f));
}
enum { LEFT_ARM = 1, RIGHT_ARM, LEFT_FORE, RIGHT_FORE, LEFT_HAND, RIGHT_HAND }; /* the same for every gun */
/* Both hands turn about the right one and drop a little; the arms only follow, from shoulders that stay where they are. */
static void bend_wrists(struct joint *pose, const float *turn, const float *about, float drop)
{
    for (int k = LEFT_ARM; k <= RIGHT_ARM; k++) {
        struct joint *const arm = &pose[k], *const fore = &pose[k + 2], *const hand = &pose[k + 4];
        float reach[3], to[3], whole[4], bent[4], swing[4];
        q_turn(fore->q, hand->t, reach);
        for (int i = 0; i < 3; i++) reach[i] += fore->t[i];
        q_turn(arm->q, reach, reach); /* from the shoulder to the hand */
        for (int i = 0; i < 3; i++) to[i] = arm->t[i] + reach[i] - about[i];
        q_turn(turn, to, to);
        for (int i = 0; i < 3; i++) to[i] += about[i];
        to[2] -= drop;
        q_mul(arm->q, fore->q, whole);
        q_mul(whole, hand->q, whole);
        q_mul(turn, whole, whole); /* how the hand is to be */
        const float v[3] = { to[0] - arm->t[0], to[1] - arm->t[1], to[2] - arm->t[2] };
        const float both = root(dot(reach, reach) * dot(v, v));
        if (!(both > 1e-6f) || dot(reach, v) < 0.0f) return;
        swing[0] = reach[1] * v[2] - reach[2] * v[1]; swing[1] = reach[2] * v[0] - reach[0] * v[2]; swing[2] = reach[0] * v[1] - reach[1] * v[0];
        swing[3] = both + dot(reach, v);
        const float size = 1.0f / root(dot(swing, swing) + swing[3] * swing[3]);
        for (int i = 0; i < 4; i++) swing[i] *= size;
        q_mul(swing, arm->q, arm->q);
        q_turn(swing, reach, reach);
        for (int i = 0; i < 3; i++) arm->t[i] = to[i] - reach[i];
        q_mul(arm->q, fore->q, bent);
        for (int i = 0; i < 3; i++) bent[i] = -bent[i];
        q_mul(bent, whole, hand->q);
    }
}
static void lower_gun(struct joint *pose, int nodes, int pistol, int both, float amount)
{
    if (nodes <= RIGHT_HAND || !(amount > 0.001f)) return;
    amount = amount > 1.0f ? 1.0f : amount;
    float hand[3], turn[4], part[4];
    if (pistol) { /* first both arms, as one piece, from the right shoulder */
        q_about(1, 10.0f * amount, turn);
        for (int k = LEFT_ARM; k <= RIGHT_ARM; k++) {
            float at[3];
            for (int i = 0; i < 3; i++) at[i] = pose[k].t[i] - pose[RIGHT_ARM].t[i];
            q_turn(turn, at, at);
            for (int i = 0; i < 3; i++) pose[k].t[i] = at[i] + pose[RIGHT_ARM].t[i];
            q_mul(turn, pose[k].q, pose[k].q);
        }
    }
    q_turn(pose[RIGHT_FORE].q, pose[RIGHT_HAND].t, hand);
    for (int i = 0; i < 3; i++) hand[i] += pose[RIGHT_FORE].t[i];
    q_turn(pose[RIGHT_ARM].q, hand, hand);
    for (int i = 0; i < 3; i++) hand[i] += pose[RIGHT_ARM].t[i];
    if (!(hand[0] > -1.0f && hand[0] < 1.0f && hand[1] > -1.0f && hand[1] < 1.0f && hand[2] > -1.0f && hand[2] < 1.0f)) return;
    if (pistol || both) {
        q_about(1, (pistol ? 15.0f : 35.0f) * amount, turn);
        if (!both) { q_about(2, 5.0f * amount, part); q_mul(part, turn, turn); }
        bend_wrists(pose, turn, hand, 0.015f * amount);
        return;
    }
    const float out = clamp((hand[0] - 0.09f) * 25.0f, 0.0f, 1.0f), drop = (0.008f + 0.007f * out) * amount;
    if (hand[0] < 0.15f) hand[0] = 0.15f;
    q_about(1, 22.0f * amount, turn); /* down */
    q_about(2, 35.0f * amount, part); q_mul(part, turn, turn);  /* in */
    q_about(0, -10.0f * amount, part); q_mul(turn, part, turn); /* over */
    for (int k = LEFT_ARM; k <= RIGHT_ARM; k++) {
        float at[3];
        for (int i = 0; i < 3; i++) at[i] = pose[k].t[i] - hand[i];
        q_turn(turn, at, at);
        for (int i = 0; i < 3; i++) pose[k].t[i] = at[i] + hand[i];
        pose[k].t[2] -= drop;
        q_mul(turn, pose[k].q, pose[k].q);
    }
}
static struct { volatile int on; volatile float ease, zoom; volatile int kill; const char *volatile hands, *volatile tag; } g_sight[4];
static float tan_(float x) { const float q = x * x; return x * (15.0f - q) / (15.0f - 6.0f * q); }
static float atan_(float x)
{
    const float y = x > 1.0f ? 1.0f / x : x, q = y * y, a = y * (0.9998660f + q * (-0.3302995f + q * (0.1801410f + q * (-0.0851563f + q * 0.0208351f))));
    return x > 1.0f ? 1.57079633f - a : a;
}
/* In the sights both arms bring the gun over, as one piece, until the line along its top runs just under the middle of the view;
 * a rifle also comes closer. The numbers are for each gun as it is held at rest, the same for the Chief and the Elites, so that
 * all it does on its own (recoil, breathing) stays. In the figure's own space: ahead, left, up, in 3.05 m units. */
static const struct { int kill; float move[3], tilt; } k_sights[] = { /* tilt: muzzle down, degrees, about its front sight */
    { 5, { -0.055f, 0.0395f, -0.0090f }, 5.0f }, /* magnum */
    { 6, { -0.100f, 0.0512f, -0.0095f } }, /* plasma pistol */
    { 7, { -0.020f, 0.0591f, -0.0375f } }, /* needler */
    { 8, { -0.045f, 0.0505f, -0.0068f } }, /* mauler */
    { 9, { -0.030f, 0.0355f, -0.0030f } }, /* SMG */
    { 10, { -0.040f, 0.0485f, -0.0110f } }, /* plasma rifle */
    { 13, { -0.050f, 0.0440f, -0.0030f } }, /* shotgun */
    { 16, { -0.045f, 0.0366f, -0.0085f } }, /* assault rifle */
    { 17, { -0.090f, 0.0563f, -0.0155f } }, /* spiker */
    { 22, { -0.030f, 0.0390f, 0.0130f } }, /* brute shot */
    { -1, { -0.020f, 0.0350f, -0.0150f } } }; /* anything else: over, and a little down */
#define FRONT_SIGHT 0.236f
__attribute__((visibility("hidden"))) void aim_gun(const char *hands, const char *slot, struct joint *pose)
{
    int player = -1;
    for (int i = 0; i < 4; i++) if (g_sight[i].hands == hands && g_sight[i].ease > 0.0f) player = i;
    if (player < 0 || slot != hands + 0x30 || *(const int *)(slot + 0x46c) <= RIGHT_HAND || !g_sight[player].tag) return;
    const float ease = g_sight[player].ease, part = ease * ease * (3.0f - 2.0f * ease);
    int k = 0;
    while (k_sights[k].kill != -1 && k_sights[k].kill != g_sight[player].kill) k++;
    /* The game tips the gun toward the crosshair by the world's field of view, but draws it with its own, so its line would pass
     * the crosshair by; the rest of the way is added here, about the eye. */
    const char *const *views = ((const char *const *(*)(void *))(g_base + 0x122f41c))(g_base + 0x128ca18);
    float down = 0.0f, turn[4];
    if (*views) {
        const char *view = *views + 0x3d0 * (u64)player;
        const float world = *(const float *)(view + 0x184) * 0.5f, low = *(const float *)(view + 0x1a8);
        if (world > 0.05f && world < 1.1f && low > -0.5f && low < 0.5f) {
            const float tipped = tan_(world) * low, drawn = world * 0.785f, gun = drawn * (g_eyes[player].drawn > 0.0f ? g_eyes[player].drawn : gun_view()) * (g_eyes[player].gun > 0.0f ? g_eyes[player].gun : 1.0f);
            const float to = tan_(gun) * tipped / tan_(drawn);
            down = (to < 0.0f ? -atan_(-to) : atan_(to)) - (tipped < 0.0f ? -atan_(-tipped) : atan_(tipped));
        }
    }
    q_about(1, down * 57.2957795f * part, turn);
    float tilt[4];
    q_about(1, k_sights[k].tilt * part, tilt);
    const float *const offset = (const float *)(g_sight[player].tag + 0x4d8); /* the gun's own, from the eye */
    const float eye[3] = { offset[0] + pose[0].t[0], offset[1] + pose[0].t[1], offset[2] + pose[0].t[2] }; /* and that of the joint both arms hang from */
    for (int arm = LEFT_ARM; arm <= RIGHT_ARM; arm++) {
        float at[3];
        for (int i = 0; i < 3; i++) at[i] = pose[arm].t[i] + k_sights[k].move[i] * part + eye[i];
        at[0] -= FRONT_SIGHT; q_turn(tilt, at, at); at[0] += FRONT_SIGHT;
        q_turn(turn, at, at);
        for (int i = 0; i < 3; i++) pose[arm].t[i] = at[i] - eye[i];
        q_mul(tilt, pose[arm].q, pose[arm].q);
        q_mul(turn, pose[arm].q, pose[arm].q);
    }
}
/* At rest the game plays a slow swaying, three seconds long, over and over. In the sights the gun is held almost still: most of
 * the way back to that animation's first frame, which is the pose the numbers above are for. In place of the call that works out
 * the pose of the animation being played, before anything is laid over it. Only for the resting ones, so firing and reloading
 * stay whole; and the game's idle flourishes do not start. */
#define SIGHTS_STILL 0.88f /* how much of the swaying is taken out */
typedef void (*frame_fn)(void *manager, void *, float weight, void *, int nodes, void *pose, void *, int);
__attribute__((visibility("hidden"))) void settle(char *manager, const char *hands, int nodes, struct joint *pose)
{
    enum { IDLE = 12, POSING = 99, MANAGER = 176, ONE = 0x34 };
    const frame_fn frame = (frame_fn)(g_base + 0x7f00a8);
    char *const slot = manager - 0x2c;
    float still = 0.0f;
    for (int i = 0; i < 4; i++) if (g_sight[i].hands == hands && slot == hands + 0x30) still = g_sight[i].ease;
    if (still > 0.0f) *(short *)(slot + 0x158) = 0;
    const int state = *(const int *)(slot + 0xbc);
    if (!(still > 0.0f) || nodes <= 1 || nodes > 64 || (state != IDLE && state != POSING)) { frame(manager, 0, 1.0f, 0, nodes, pose, 0, 0); return; }
    struct joint rest[64];
    u64 copy[MANAGER / 8];
    for (int i = 0; i < nodes; i++) rest[i] = pose[i];
    for (int i = 0; i < MANAGER / 8; i++) ((volatile u64 *)copy)[i] = *(const u64 *)(manager + i * 8);
    frame(manager, 0, 1.0f, 0, nodes, pose, 0, 0);
    char *channel = (char *)copy;
    if (channel[ONE + 0x11] && *(const int *)(channel + ONE) != -1 && *(const short *)(channel + ONE + 10) >= 0) channel += ONE; /* the one it plays */
    ((void (*)(void *, float))(g_base + 0x7f6618))(channel, 0.0f);
    frame(copy, 0, 1.0f, 0, nodes, rest, 0, 0);
    still *= still * (3.0f - 2.0f * still) * SIGHTS_STILL;
    for (int k = 1; k < nodes; k++) {
        float *const q = pose[k].q, *const to = rest[k].q;
        const float near = q[0] * to[0] + q[1] * to[1] + q[2] * to[2] + q[3] * to[3], side = near < 0.0f ? -still : still;
        float size = 0.0f;
        for (int i = 0; i < 4; i++) { q[i] = q[i] * (1.0f - still) + to[i] * side; size += q[i] * q[i]; }
        if (size > 1e-6f) { size = 1.0f / root(size); for (int i = 0; i < 4; i++) q[i] *= size; }
        for (int i = 0; i < 3; i++) pose[k].t[i] += (rest[k].t[i] - pose[k].t[i]) * still;
    }
}
/* The game's bob only tips the gun, by a degree or so; the view does not move. It is 20 frames long and holds two steps, one to
 * each side, with the gun thrown up on only one of them, so it cannot be laid on much stronger without looking like a skip. On a
 * sprint the head goes down and up with every step: quickly down as the foot lands, slower up again. It also leans over the
 * foot it lands on. The arms go half as far up and down and not to the side, so that the gun moves on the screen too. */
#define SPRINT_HEAD (0.030f / 3.048f) /* meters, up and as much down */
#define SPRINT_SIDE (0.015f / 3.048f) /* to each side */
#define SPRINT_NOD 0.4f               /* degrees, looking down at the bottom of a step */
#define SPRINT_LEAN 0.6f
#define SPRINT_DROP 0.35f             /* of a step is spent going down */
static float wave(float turn) /* a cosine, near enough: 1 at 0, -1 at 0.5 */
{
    turn -= (float)(int)turn;
    const float v = 4.0f * (turn < 0.5f ? 0.5f - turn : turn - 0.5f) - 1.0f;
    return v * (1.5f - 0.5f * v * v);
}
static void step(char *channel, struct joint *pose, int nodes, float amount)
{
    const int camera = *(const int *)(channel - 0xdc + 0x1174);
    const char *animation = ((const char *(*)(void *))(g_base + 0xa08afc))(channel);
    const int frames = animation ? *(const short *)(animation + 0x10) : 0;
    const float at = *(const float *)(channel + 0x18);
    if (camera <= RIGHT_HAND || camera >= nodes || frames < 4 || !(at >= 0.0f && at <= (float)frames)) return;
    const float both = at / (float)frames; /* the feet land at 0.2 and 0.7; at 0.7 the game's bob has the gun highest */
    float one = 2.0f * both + 0.95f, nod[4], lean[4];
    one -= (float)(int)one;
    const float high = amount * wave(one < SPRINT_DROP ? 0.5f * one / SPRINT_DROP : 0.5f + 0.5f * (one - SPRINT_DROP) / (1.0f - SPRINT_DROP));
    const float left = amount * wave(both + 0.8f);
    pose[camera].t[1] += SPRINT_SIDE * left;
    pose[camera].t[2] += SPRINT_HEAD * high;
    for (int k = LEFT_ARM; k <= RIGHT_ARM; k++) pose[k].t[2] += SPRINT_HEAD * 0.5f * high;
    q_about(1, -SPRINT_NOD * high, nod);
    q_about(0, -SPRINT_LEAN * left, lean);
    q_mul(nod, lean, nod);
    q_mul(nod, pose[camera].q, pose[camera].q);
}
/* ---- recoil ----
 * Most of the game's guns have none. The aim goes up with each shot, the way the game does it for its few guns that kick
 * (hook_shot, cap.s: as it adds that up for each local player who sees through the shooter's eyes), and the gun is pushed back
 * for a sixth of a second. Half as much from the hip. Only this device's own aim is touched, as if the stick had moved it. */
#define KICK_TIME 0.15f
static const struct { int kill; float up, back; } k_kicks[] = { /* degrees, meters */
    { 5, 0.6f, 0.012f }, { 6, 0.1f, 0.005f }, { 7, 0.1f, 0.004f }, { 8, 0.6f, 0.014f }, { 9, 0.15f, 0.005f }, { 10, 0.1f, 0.005f },
    { 13, 1.4f, 0.025f }, { 16, 0.15f, 0.006f }, { 17, 0.15f, 0.006f }, { 22, 1.2f, 0.022f } };
static volatile int g_kind[4] = { -1, -1, -1, -1 }; /* the gun in each local player's hand */
static struct { float back; double when; } g_kick[4];
static float fire_speed_of(int player, int hand);
static float settled(int player) /* how much of the last kick is left */
{
    const float t = 1.0f - (float)(now() - g_kick[player].when) / KICK_TIME;
    return t > 0.0f && t <= 1.0f ? t * t : 0.0f;
}
__attribute__((visibility("hidden"))) float shot(int player, float recoil)
{
    if (player < 0 || player > 3 || !g_value[RECOIL]) return recoil;
    for (u64 i = 0; i < sizeof k_kicks / sizeof *k_kicks; i++) if (k_kicks[i].kill == g_kind[player]) {
        const float part = 0.5f + 0.5f * g_sight[player].ease, back = g_kick[player].back * settled(player) + k_kicks[i].back * part;
        g_kick[player].back = back < 2.5f * k_kicks[i].back ? back : 2.5f * k_kicks[i].back;
        g_kick[player].when = now();
        return recoil + k_kicks[i].up * part * 0.01745329252f;
    }
    return recoil;
}
static void kick(const char *hands, const char *slot, struct joint *pose)
{
    const char *const *all = ((const char *const *(*)(void *))(g_base + 0x122f41c))(g_base + FIRST_PERSON);
    if (!*all || *(const int *)(slot + 0x46c) <= RIGHT_HAND) return;
    const long player = (hands - *all) / 0x2430;
    if (player < 0 || player > 3) return;
    const float left = settled((int)player);
    for (int arm = LEFT_ARM; arm <= RIGHT_ARM && left > 0.0f; arm++) pose[arm].t[0] -= g_kick[player].back * left / 3.048f;
}
/* The game keeps the gun on the crosshair, so with that in the middle the gun comes up as well, into the view. Both arms go down
 * again by about as much, still pointing the same way; in the sights they are where they have to be. */
#define CENTER_DROP 0.0165f /* 5 cm */
static void drop(const char *hands, const char *slot, struct joint *pose)
{
    if (!g_value[CENTER] || *(const int *)(slot + 0x46c) <= RIGHT_HAND) return;
    float ease = 0.0f;
    for (int i = 0; i < 4; i++) if (g_sight[i].hands == hands) ease = g_sight[i].ease;
    for (int arm = LEFT_ARM; arm <= RIGHT_ARM; arm++) pose[arm].t[2] -= CENTER_DROP * (1.0f - ease * ease * (3.0f - 2.0f * ease));
}
static void hurry(const char *hands, const char *slot)
{
    enum { FIRE = 6, CHANNEL = 0x34 };
    const char *const *all = ((const char *const *(*)(void *))(g_base + 0x122f41c))(g_base + FIRST_PERSON);
    const long player = *all ? (hands - *all) / 0x2430 : -1;
    if (player < 0 || player > 3) return;
    const float speed = fire_speed_of((int)player, slot != hands + 0x30);
    if (!(speed > 0.0f)) return;
    for (int i = 0; i < 2; i++) { /* the one that plays, and the one it is fading from */
        char *const channel = (char *)slot + 0x2c + CHANNEL * i;
        if (channel[0x11] && *(const int *)channel != -1 && *(const int *)(channel + 4) == FIRE && *(const short *)(channel + 10) >= 0) *(float *)(channel + 0x14) = speed;
    }
}
__attribute__((visibility("hidden"))) void finish_pose(const char *hands, const char *slot, struct joint *pose)
{
    aim_gun(hands, slot, pose);
    kick(hands, slot, pose);
    drop(hands, slot, pose);
    hurry(hands, slot);
}
/* ---- armor ----
 * The game leaves every bot in a lobby in the same plain armor. Each gets a whole matching set instead, by its number (hook_dress,
 * cap.s): odd ones are Spartans, even ones Elites. In what they are set up with, so every player sees the same. */
__attribute__((visibility("hidden"))) void dress(u8 *bot, int id)
{
    static const u8 spartans[7][4] = { { 0, 0, 0, 0 }, { 1, 1, 1, 1 }, { 2, 2, 2, 2 }, { 3, 3, 3, 3 }, { 4, 4, 4, 5 }, { 5, 5, 5, 4 }, { 7, 7, 7, 6 } }; /* helmet, shoulders, body */
    const int number = id >= 1 && id <= 15 ? id - 1 : 0, elite = number & 1;
    for (int i = 0; i < 4; i++) bot[0x2e + 4 * elite + i] = elite ? (u8)(number / 2 % 5) : spartans[number / 2 % 7][i];
}
/* Whether a piece of armor that has to be earned can be worn: in place of the game's own check (0x9d545c), which goes on when this says 0. */
__attribute__((visibility("hidden"))) int unlocked(void) { return g_value[ARMOR]; }
__attribute__((visibility("hidden"))) char *g_unlock; /* where it goes on */
/* The reticle's size for each local player, with all that goes into it (hook_reticle, cap.s). */
#define SIGHTS_RETICLE 0.8f
static float g_reticle[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
/* Of the things that hang on the reticle's place, only the reticle itself: pictures are asked for from 0x9f2198, texts (0x9f3468) and groups from elsewhere. */
__attribute__((visibility("hidden"))) float reticle_size(const char *draw, u32 player, const char *from)
{
    if (from != g_base + 0x9f219c) return 1.0f;
    const u32 picture = *(const u32 *)(*(const char *const *)(draw + 0x20) + 0x4c) & 0xffff;
    return g_scan_state != 2 || g_reticles[picture >> 3] >> (picture & 7) & 1 ? g_reticle[player] : 1.0f;
}
static float g_open[4] = { 1.0f, 1.0f, 1.0f, 1.0f }; /* wider as shots stray */
typedef void (*overlay_fn)(void *, void *, void *, int, void *, void *, int, float);
__attribute__((visibility("hidden"))) void bob(void *channel, const char *hands, overlay_fn lay, int nodes, void *pose, void *none, int zero, float strength)
{
    for (int i = 0; i < 4; i++) if (hands && g_sight[i].hands == hands) strength *= 1.0f - 0.7f * g_sight[i].ease; /* held steadier in the sights */
    lay(channel, 0, 0, nodes, pose, 0, 0, strength);
    for (int i = 0; i < 4; i++) if (hands && g_bob[i].hands == hands) {
        lower_gun((struct joint *)pose, nodes, g_bob[i].pistol, *(const int *)(hands + 0x11f8) != -1, g_bob[i].low * strength);
        for (float more = g_bob[i].more; more > 0.001f; more -= 1.0f) lay(channel, 0, 0, nodes, pose, 0, 0, strength * (more < 1.0f ? more : 1.0f));
        if (g_bob[i].low > 0.0f) step(channel, pose, nodes, g_bob[i].low * strength);
    }
}
/* ---- aiming down the sights ----
 * Held on the trigger that fires the left gun of two. A gun with a scope gets the game's own zoom, which everyone in a game
 * already knows of; any other gets a narrower view here, and is called out to the others as the "down" signal, next to
 * sprint's "up". The buttons are moved in the game's own table of them, and only on foot: vehicles keep theirs. */
#define SIGHTS_SPEED 0.5f
#define SIGHTS_PISTOL 1.7f /* how much closer things look */
#define SIGHTS_LONG 2.0f
enum { DO_SWITCH_GRENADE = 1, DO_MELEE = 5, DO_GRENADE = 7, DO_FIRE = 8, DO_ZOOM = 14, DPAD_LEFT = 4 };
static int pad_of(u32 player) /* 4: none */
{
    const char *const *users = ((const char *const *(*)(void *))(g_base + 0x122f41c))(g_base + 0x128d220);
    const int who = *users ? *(const int *)(*users + 4 + 4 * player) : -1;
    const u32 pad = who == -1 ? 4 : *(const u32 *)(*users + 0x34 + 4 * (u64)(who & 0xffff));
    return pad < 4 ? (int)pad : 4;
}
/* Whose rumble goes where: the controller that this player's input comes from. The game looks for the first one signed in as that
 * player instead, which with two of them connected can be the one nobody is playing on. */
static int whose(int user)
{
    const int pad = (u32)user < 4 ? pad_of((u32)user) : 4;
    return pad < 4 ? pad : ((int (*)(int))(g_base + 0xaa0b28))(user);
}
/* The pull of the trigger, 0 to 1, as steps: 1 as soon as it moves, 2 all the way. It has to go back a little further than it came. */
static int pulled(float amount, int was, int steps)
{
    if (steps > 1 && amount >= (was == 2 ? 0.8f : 0.9f)) return 2;
    return amount >= (was ? 0.06f : 0.1f);
}
/* The game counts a trigger as pulled all the way as soon as the pad sends its button, which most Android pads do along with how
 * far it is; so how far is taken from where the game notes that down (0x45ed7d8: four pads of 0x38 bytes: in use, device, ...,
 * the two triggers at 0x18). Some pads call the left one a brake, which the game does not ask for. */
typedef float (*axis_fn)(const void *event, int axis, u64 finger);
static axis_fn g_axis;
static volatile u8 g_brake[4];
static float axis(const void *event, int which, u64 finger)
{
    const float value = g_axis(event, which, finger);
    if (which == 17) { /* the left trigger; 23 is the brake */
        const int device = ((int (*)(const void *))(g_base + 0x1235680))(event);
        const float brake = g_axis(event, 23, finger);
        for (int i = 0; i < 4; i++) {
            const int *pad = (const int *)(g_base + 0x45ed7d8 + 0x38 * i);
            if (pad[0] && pad[1] == device) g_brake[i] = brake >= 1.0f ? 255 : brake > 0.0f ? (u8)(brake * 255.0f) : 0;
        }
    }
    return value;
}
static void extend_input(void)
{
    void *volatile *const slot = (void *volatile *)(g_base + 0x127ec58);
    if (*slot == (void *)axis) return;
    const u64 page = (u64)slot & ~0x3fffull;
    if (mprotect((void *)page, 0x4000, 3)) return;
    g_axis = (axis_fn)*slot;
    __atomic_thread_fence(__ATOMIC_RELEASE);
    *slot = (void *)axis;
    mprotect((void *)page, 0x4000, 1);
}
static int pull_of(int pad, int right) /* 0 to 255 */
{
    const u8 told = *(const volatile u8 *)(g_base + 0x45ed7d8 + 0x38 * pad + 0x18 + right), brake = right ? 0 : g_brake[pad];
    return told > brake ? told : brake;
}
/* ---- a controller read over USB, with rumble ----
 * Android gives no rumble for controllers in Xbox mode, and has their sticks and triggers mixed up. UsbPad.java talks to them itself,
 * and what they say goes where the game notes down what Android tells it (0x45ed7d8, behind the lock at 0x45ed7ac), as one more
 * device. From there on it is a controller like any other: dead zones, triggers and all. */
struct seat { int connected, device; unsigned short keys, hat, taps, pad0; int left_key, right_key; u8 left, right, pad1[6]; long polled; unsigned short buttons; u8 lt, rt; short stick[4]; int pad2; };
_Static_assert(sizeof(struct seat) == 0x38 && __builtin_offsetof(struct seat, left) == 0x18 && __builtin_offsetof(struct seat, buttons) == 0x28, "seat");
#define USB_PAD (-0x5553)
static volatile int g_usb = -1; /* which of the four it is */
static volatile u32 g_motors;   /* strong << 16 | weak, as last asked for, */
static volatile double g_asked_motors; /* and when: the game does so with every frame */
static volatile int g_first;    /* the first player's controller, */
static volatile u32 g_shakes;   /* and what the game last asked of its motors, for the device's own */
static volatile double g_asked_shakes; /* when */
static void put_time(volatile double *at) { __atomic_store_n((volatile long *)at, ((union { double d; long l; }) { now() }).l, __ATOMIC_RELEASE); }
static double ago(const volatile double *at) { return now() - ((union { long l; double d; }) { __atomic_load_n((const volatile long *)at, __ATOMIC_ACQUIRE) }).d; }
static volatile int g_motor;    /* whether this device has one */
static volatile int g_buzz;     /* a short buzz to show a setting just made, by which motors, */
static volatile double g_buzzed; /* and since when */
static void buzz(int by) { g_buzz = by; put_time(&g_buzzed); }
static int buzzing(int by) { return g_buzz & by && ago(&g_buzzed) < 0.35; }
static struct seat *seats(void) { return (struct seat *)(g_base + 0x45ed7d8); }
static void seats_lock(int on) { ((int (*)(void *))(g_base + (on ? 0x1234d50 : 0x1234da0)))(g_base + 0x45ed7ac); }
static void vacate(struct seat *s) { memset(s, 0, sizeof *s); }
/* Takes the place of the devices Android had it as, so that it stays the same player. */
static void usb_take(const int *ids, int count)
{
    int at = -1;
    seats_lock(1);
    struct seat *const s = seats();
    for (int i = 0; i < 4; i++) for (int k = 0; k <= count; k++) if (s[i].connected && s[i].device == (k < count ? ids[k] : USB_PAD)) { vacate(&s[i]); break; }
    for (int i = 0; i < 4 && at < 0; i++) if (!s[i].connected) { at = i; s[i].connected = 1; s[i].device = USB_PAD; }
    seats_lock(0);
    if (at >= 0) g_brake[at] = 0;
    g_motors = 0;
    g_usb = at;
}
static void usb_give(int gone) /* gone: unplugged; else it is Android's for a while, and at rest */
{
    seats_lock(1);
    struct seat *const s = seats();
    for (int i = 0; i < 4; i++) if (s[i].connected && s[i].device == USB_PAD) { vacate(&s[i]); if (!gone) { s[i].connected = 1; s[i].device = USB_PAD; } }
    seats_lock(0);
    g_usb = -1;
    g_motors = 0;
}
static int usb_says(int buttons, int triggers, int left, int right) /* triggers: left | right << 8; sticks: x | y << 16, up and right more */
{
    const int at = g_usb;
    if (at < 0) return 0;
    seats_lock(1);
    struct seat *const s = &seats()[at];
    const int mine = s->connected && s->device == USB_PAD;
    if (mine) {
        const unsigned short now_ = (unsigned short)buttons & 0xf7ff;
        s->taps |= now_ & ~s->buttons;
        s->keys = now_; s->hat = 0; s->buttons = now_;
        s->left_key = s->right_key = 0;
        s->left = s->lt = (u8)triggers; s->right = s->rt = (u8)(triggers >> 8);
        s->stick[0] = (short)left; s->stick[1] = (short)(left >> 16); s->stick[2] = (short)right; s->stick[3] = (short)(right >> 16);
    }
    seats_lock(0);
    return mine;
}
/* The other controllers, which Android has: as many of them as it can shake, Pads.java does. */
static struct { volatile u32 motors; volatile double asked; } g_stir[4];
static volatile int g_moving; /* the places with such a one, a bit each, */
static volatile int g_apart;  /* and of those the ones that are not part of this device */
static int rumbled(u64 player, u32 strong, u32 weak)
{
    if (player < 4) { g_stir[player].motors = (strong & 0xffff) << 16 | (weak & 0xffff); put_time(&g_stir[player].asked); }
    if ((int)player == g_usb) { g_motors = (strong & 0xffff) << 16 | (weak & 0xffff); put_time(&g_asked_motors); }
    if ((int)player == g_first) { g_shakes = (strong & 0xffff) << 16 | (weak & 0xffff); put_time(&g_asked_shakes); }
    return ((int (*)(u64, u32, u32))(g_base + 0x116ac30))(player, strong, weak);
}
/* ---- a rumble of its own for each gun ----
 * The game has six for all of its guns, 0.14 s each: those of fast ones run into each other, and the assault rifle, the SMG and the
 * Battle Rifle feel the same. A shot's rumble is taken out of the game's list as it comes in (its kind to -1, which the game passes
 * over) and played by the numbers here: how hard the strong motor and the weak one go, 0 to 1, and for how long. A device's one
 * motor goes by the harder of the two. Turrets, vehicles, melee and hits stay the game's. (bots_felt, bots.s) */
#define RUMBLES 0x129d918 /* for each player on this device, by thread */
static const struct { u8 kill, takes; float strong, weak, time; } k_felt[] = { /* `takes`: of g_felt, what its shots have in the game */
    { 5, 2, 0.50f, 0.85f, 0.080f },  /* Magnum */
    { 6, 2, 0.15f, 0.55f, 0.060f },  /* plasma pistol */
    { 7, 1, 0.05f, 0.50f, 0.040f },  /* needler */
    { 8, 2, 0.80f, 0.90f, 0.120f },  /* mauler */
    { 9, 1, 0.15f, 0.60f, 0.040f },  /* SMG */
    { 10, 1, 0.10f, 0.65f, 0.060f }, /* plasma rifle */
    { 11, 1, 0.45f, 0.90f, 0.050f }, /* Battle Rifle: three of them */
    { 12, 3, 0.30f, 0.75f, 0.060f }, /* carbine */
    { 13, 6, 0.95f, 1.00f, 0.190f }, /* shotgun */
    { 14, 6, 1.00f, 0.95f, 0.230f }, /* sniper rifle */
    { 15, 6, 0.35f, 0.95f, 0.170f }, /* beam rifle */
    { 16, 1, 0.45f, 0.75f, 0.060f }, /* assault rifle */
    { 17, 1, 0.60f, 0.60f, 0.065f }, /* spiker */
    { 18, 6, 0.90f, 0.70f, 0.170f }, /* fuel rod gun */
    { 20, 4, 1.00f, 1.00f, 0.300f }, /* rocket launcher */
    { 22, 6, 0.85f, 0.75f, 0.130f }, /* brute shot */
};
struct felt { int tag, kind; float scale; }; /* one of eight: which response, which of its two versions, how strong */
/* The gun that this player has just fired: of two, the one that was the last to. None that has such a shot: -1. */
static int felt_now(int player, int takes)
{
    const char *const *globals = ((const char *const *(*)(void *))(g_base + 0x122f41c))(g_base + 0x12d5f90);
    const char *headers = *globals ? *(const char *const *)(*globals + 0x48) : 0;
    const int unit = g_own[player][0];
    if (!headers || unit == -1 || !*(const u32 *)(headers + (u64)(unit & 0xffff) * 16 + 12)) return -1;
    const char *u = object_memory(headers, unit);
    int found = -1, last = 0;
    for (int hand = 0; hand < 2 && *(const short *)(u + 0x246) == -1; hand++) {
        const int slot = *(const signed char *)(u + 0x25a + hand), weapon = slot >= 0 && slot < 4 ? *(const int *)(u + 0x260 + slot * 4) : -1;
        if (weapon == -1 || !*(const u32 *)(headers + (u64)(weapon & 0xffff) * 16 + 12)) continue;
        const char *w = object_memory(headers, weapon);
        const int kill = barrel_type(tag_get(*(const unsigned short *)w)), fired = *(const int *)(w + 0x268);
        for (int i = 0; i < (int)(sizeof k_felt / sizeof *k_felt); i++)
            if (k_felt[i].kill == kill && k_felt[i].takes & takes && (found < 0 || fired > last)) { found = i; last = fired; }
    }
    return found;
}
/* The game adds up a player's rumbles: `all` are the eight, with their ages at 0x60; what else there is goes in `out`, strong and weak. */
__attribute__((visibility("hidden"))) void felt(char *all, float *out)
{
    static struct { int kind; float scale; } own[4][8]; /* kind: 1 and up, in k_felt */
    const char *const *first = ((const char *const *(*)(void *))(g_base + 0x122f41c))(g_base + RUMBLES);
    const long player = *first ? (all - *first) / 0x88 : -1;
    if (player < 0 || player > 3) return;
    struct felt *const each = (struct felt *)all;
    const float *const age = (const float *)(all + 0x60);
    float strong = 0.0f, weak = 0.0f;
    int looked = 0;
    for (int i = 0; i < 8; i++) {
        if (each[i].tag == -1) { own[player][i].kind = 0; continue; }
        if (each[i].kind != -1) { /* a new one, or one of the game's */
            own[player][i].kind = 0;
            if (!looked) { ensure_scanned(); looked = 1; }
            const int takes = g_scan_state == 2 ? g_felt[each[i].tag & 0xffff] : 0, which = takes ? felt_now((int)player, takes) : -1;
            if (which < 0) continue;
            own[player][i].kind = which + 1; own[player][i].scale = each[i].scale;
            each[i].kind = -1;
        }
        const int k = own[player][i].kind - 1;
        if (k < 0) continue;
        const float t = age[i] / k_felt[k].time;
        if (!(t >= 0.0f && t < 1.0f)) { own[player][i].kind = 0; continue; }
        /* The next shot may come before this one has faded: the harder of them counts, so that they stay apart. */
        const float left = (t < 0.5f ? 1.0f : 1.4f - 0.8f * t) * own[player][i].scale;
        if (left * k_felt[k].strong > strong) strong = left * k_felt[k].strong;
        if (left * k_felt[k].weak > weak) weak = left * k_felt[k].weak;
    }
    out[0] += strong; out[1] += weak;
}
/* What the motors are to do now, strong | weak << 8, 0 to 255. Nothing once the game has not asked for a quarter of a second. */
static int motors_now(int show, u32 motors, const volatile double *asked)
{
    if (show) motors = 0x80008000u;
    if (!(g_value[VIBRATE] & BY_CONTROLLER) || !(show || ago(asked) < 0.25)) return 0;
    int out = 0;
    for (int i = 0; i < 2; i++) {
        const u32 want = (i ? motors & 0xffff : motors >> 16) * (u32)g_value[RUMBLE] / 4 >> 8; /* 4 is 100% */
        out |= (int)(want > 255 ? 255 : want) << 8 * i;
    }
    return out;
}
static int usb_motors(void) { return g_usb < 0 ? 0 : motors_now(buzzing(BY_CONTROLLER), g_motors, &g_asked_motors); }
static int pad_seated(int seat)
{
    if ((u32)seat > 3) return 0;
    seats_lock(1);
    const struct seat *const s = &seats()[seat];
    const int device = s->connected && s->device > 0 ? s->device : 0;
    seats_lock(0);
    return device;
}
static int pad_motors(int seat)
{
    if ((u32)seat > 3) return 0;
    const int moving = g_moving, first = moving >> (g_first & 3) & 1 ? g_first : __builtin_ctz((u32)moving | 16); /* who feels a setting just made */
    return motors_now(seat == first && buzzing(BY_CONTROLLER), g_stir[seat].motors, &g_stir[seat].asked);
}
/* The same for the device's one motor, which goes by the stronger of the two. -1: the setting is off. */
static int device_motor(void)
{
    if (!(g_value[VIBRATE] & BY_DEVICE)) return -1;
    if (buzzing(BY_DEVICE)) return 255 * g_value[DEVICE] / 4;
    if (!(ago(&g_asked_shakes) < 0.25)) return 0;
    if (g_value[VIBRATE] & BY_CONTROLLER && g_apart >> (g_first & 3) & 1) return 0; /* the first player's controller does it, and nobody holds this device */
    const u32 both = g_shakes, strong = both >> 16, weak = both & 0xffff;
    return (int)((strong > weak ? strong : weak) * (u32)g_value[DEVICE] / 4 >> 8);
}
/* Gives the controller back to Android's own driver, which claiming it put off. */
static int usb_back(int fd, int interface_)
{
    struct { int number, code; void *data; } request = { interface_, 0x5517, 0 }; /* USBDEVFS_CONNECT */
    return ioctl(fd, 0xc0105512, &request); /* USBDEVFS_IOCTL */
}
/* ---- aiming by moving the device ----
 * Android tells how fast the device turns, some 200 times a second, on a thread of its own; `Tuning_tilt` adds that up as turns of
 * the view, and `sights` takes what has gathered at every look at the controls, but only uses it while aiming, or always. So there is no
 * rest position: it goes on from however the device is held as the aim comes up. */
#define GYRO_STILL 0.035f /* radians a second, 2 degrees: slower than this it fades out, which leaves out the trembling of hands */
static volatile int g_turned[2]; /* to the left and up, in millionths of a radian */
static void tilt(int gravity, int rotation, long time, float x, float y, float z)
{
    static float up[3]; /* where up is, from the screen; only this thread uses it and the next */
    static long last;
    /* from the device's own sides to those of the screen as it is held; z comes out of the screen */
    const float right = rotation == 1 ? -y : rotation == 2 ? -x : rotation == 3 ? y : x;
    const float top = rotation == 1 ? x : rotation == 2 ? -y : rotation == 3 ? -x : y;
    if (gravity) {
        const float size = root(right * right + top * top + z * z);
        if (size > 5.0f && size < 15.0f) { up[0] = right / size; up[1] = top / size; up[2] = z / size; }
        return;
    }
    const float dt = (float)(time - last) * 1e-9f;
    last = time;
    if (!(dt > 0.0f && dt < 0.05f) || !(right * right + top * top + z * z < 1e4f)) return;
    /* Turning around the line that points up, whichever way the screen leans. People do not turn around exactly that line, so what is
     * up to 45 degrees off counts in full. Without gravity to go by, around the screen's own upright. */
    float left = top;
    if (up[1] * up[1] + up[2] * up[2] > 0.05f) {
        const float around = top * up[1] + z * up[2], most = root(top * top + z * z), wide = (around < 0.0f ? -around : around) * 1.41f;
        left = wide < most ? wide : most;
        if (around < 0.0f) left = -left;
    }
    const float rate = root(left * left + right * right), part = rate < GYRO_STILL ? rate / GYRO_STILL : 1.0f;
    static float rest[2];
    const float turn[2] = { left * part * dt * 1e6f + rest[0], right * part * dt * 1e6f + rest[1] };
    for (int i = 0; i < 2; i++) { const int whole = (int)turn[i]; rest[i] = turn[i] - (float)whole; __atomic_fetch_add(&g_turned[i], whole, __ATOMIC_RELAXED); }
}
/* Whether the player can look around now: not while the game keeps the controls to itself, nor while a scene or a film has the camera. */
static int looks(const char *user, u32 player, const char *u)
{
    const char *const *view = ((const char *const *(*)(void *))(g_base + 0x122f41c))(g_base + 0x128c9b0);
    return u && !(user[-(long)(0x10 + 0xec * player) + 0xc] & 1) && *view && (u32)*(const int *)(*view + 0x644 + 12 * player) < 2; /* own eyes, or from behind */
}
/* In a seat with a pace of its own, such as a turret's, the device turns no faster than the stick can: degrees a second, or 0. */
static void seat_pace(const char *u, int seat, float *most)
{
    const char *const *globals = ((const char *const *(*)(void *))(g_base + 0x122f41c))(g_base + 0x12d5f90);
    const char *headers = *globals ? *(const char *const *)(*globals + 0x48) : 0;
    const int parent = u ? *(const int *)(u + 0x10) : -1;
    most[0] = most[1] = 0.0f;
    if (seat < 0 || parent == -1 || !headers || !*(const u32 *)(headers + (u64)(parent & 0xffff) * 16 + 12)) return;
    const char *vehicle = tag_get(*(const unsigned short *)object_memory(headers, parent));
    if (!vehicle || seat >= *(const int *)(vehicle + 0x2a0) || !*(const u32 *)(vehicle + 0x2a4)) return;
    const float *pace = (const float *)(tag_memory(*(const u32 *)(vehicle + 0x2a4)) + 0xe4 * seat + 0x48); /* sideways at rest and at speed, then up */
    for (int i = 0; i < 2; i++) most[i] = pace[2 * i] > pace[2 * i + 1] ? pace[2 * i] : pace[2 * i + 1];
}
/* `level` of a scope, or -1 for a gun's own sights. `most`: how fast it may turn, sideways and up, or 0. */
static void aim_by_gyro(char *user, int aiming, const char *tag, int level, double time, const float *most)
{
    static double before;
    const int left = __atomic_exchange_n(&g_turned[0], 0, __ATOMIC_RELAXED), up = __atomic_exchange_n(&g_turned[1], 0, __ATOMIC_RELAXED);
    const int fresh = time - before < 0.1 && time >= before; /* else it gathered while the game was paused */
    const float past = (float)(time - before);
    before = time;
    if (!aiming || !fresh || !(g_value[GYRO_X] | g_value[GYRO_Y])) return;
    float scale = 0.25e-6f;
    if (level >= 0 && tag) { /* as the game works out how close a scope brings things; the closer, the slower */
        const int count = *(const short *)(tag + 0x33e);
        const float least = *(const float *)(tag + 0x340) > 0.0f ? *(const float *)(tag + 0x340) : 1.0f, most = *(const float *)(tag + 0x344) > 0.0f ? *(const float *)(tag + 0x344) : 1.0f;
        const float closer = count > 1 ? least * exp_2(log_2(most / least) * (float)level / (float)(count - 1)) : least;
        if (closer > SIGHTS_LONG) scale *= SIGHTS_LONG / closer;
    }
    float *const look = (float *)(user + 0xc); /* sideways, 0 to 2 pi and more to the left; up and down */
    float turn[2] = { (float)left * (float)g_value[GYRO_X] * scale, (float)up * (float)g_value[GYRO_Y] * scale };
    for (int i = 0; i < 2; i++) {
        if (g_value[FLIP_GYRO] & (i ? FLIP_UP : FLIP_SIDE)) turn[i] = -turn[i];
        if (most[i] > 0.0f) turn[i] = clamp(turn[i], -most[i] * DEG * past, most[i] * DEG * past);
    }
    float yaw = look[0] + turn[0];
    const float full = 6.283185482f, pitch = look[1] + turn[1];
    if (!(yaw > -full && yaw < 2.0f * full) || !(pitch > -10.0f && pitch < 10.0f)) return;
    look[0] = yaw < 0.0f ? yaw + full : yaw > full ? yaw - full : yaw;
    look[1] = clamp(pitch, -1.492256522f, 1.492256522f); /* a gun's own narrower limits come in at the next look, as with the stick */
}
/* Whether whoever is in this seat drives it or shoots with it: else they are a passenger with their own gun. */
static int at_the_wheel(const char *u, int seat)
{
    const char *const *globals = ((const char *const *(*)(void *))(g_base + 0x122f41c))(g_base + 0x12d5f90);
    const char *headers = *globals ? *(const char *const *)(*globals + 0x48) : 0;
    const int parent = u ? *(const int *)(u + 0x10) : -1;
    if (seat < 0 || parent == -1 || !headers || !*(const u32 *)(headers + (u64)(parent & 0xffff) * 16 + 12)) return 0;
    const char *vehicle = tag_get(*(const unsigned short *)object_memory(headers, parent));
    if (!vehicle || seat >= *(const int *)(vehicle + 0x2a0) || !*(const u32 *)(vehicle + 0x2a4)) return 0;
    return (*(const u32 *)(tag_memory(*(const u32 *)(vehicle + 0x2a4)) + 0xe4 * seat) & 0xc) != 0;
}
/* The first player's own button layout. The game looks up every action's button in a table, for each controller; it is filled in anew
 * with each frame, and what the game itself had there goes back when a layout of the game's own is chosen. An action without a button
 * points at one that nobody can press: the fourth controller's, which is the nearest thing in reach that stays still. */
/* A row with two buttons, or with one that the game's controller does not have (buttons.h), goes by a button that there is not: rear_update makes it up out of them.
 * The game finds a controller's buttons by counting on from its first, 12 bytes each, and how long each was held in another list, 16 to a
 * controller; so these are numbers past the 16 that fall, in both, on controllers that nobody has: from `first`, `room` of them. */
static const struct { u8 first, room, on; } k_spare[3] = { { 48, 10, 2 }, { 22, 10, 2 }, { 23, 9, 3 } };
static struct { int count; u8 row[11], key[BT_ROWS]; } g_spare; /* what each stands for; by which button, real or not, each row goes */
static volatile u64 g_rear_now; /* the other buttons that the first player holds, a bit each */
static struct { int on, pad; u8 base[28], set[28]; } g_table;
static int same(const u8 *a, const u8 *b, int n) { while (n && *a == *b) { a++; b++; n--; } return !n; }
static u8 *table_of(int pad) { return (u8 *)g_base + 0x12aa000 + 0x34 * pad + 8; }
static void own_buttons(int pad, int wanted, int vehicle)
{
    static const u8 none[3] = { 64, 43, 22 };
    if (g_table.on && (!wanted || pad != g_table.pad)) {
        u8 *const was = table_of(g_table.pad);
        if (same(was, g_table.set, 28)) memcpy(was, g_table.base, 28);
        g_table.on = 0; g_spare.count = 0;
    }
    if (!wanted) return;
    own_suit();
    u8 *const table = table_of(pad);
    if (!g_table.on || !same(table, g_table.set, 28)) memcpy(g_table.base, table, 28); /* the game has just set it */
    g_table.on = 1; g_table.pad = pad;
    int count = 0;
    const int room = *(const u8 *)(g_base + 0x14a1372 + k_spare[pad].on) == 1 ? 0 : k_spare[pad].room; /* someone has that controller after all */
    for (int i = vehicle ? BT_FOOT : 0; i < (vehicle ? BT_ROWS : BT_FOOT); i++) {
        const int first = g_bt.map[g_bt.layout - 1][i], two = g_bt.more[g_bt.layout - 1][i] != B_NONE;
        g_spare.key[i] = (u8)(first < B_NONE ? first : B_NONE);
        /* aiming and sprinting are looked up here, not by the game */
        if (!(two || first > B_REAR) || !bt_there(i) || i == ON_SPRINT || i == ON_AIM || count >= room) continue;
        g_spare.row[count] = (u8)i; g_spare.key[i] = (u8)(k_spare[pad].first + count++);
    }
    g_spare.count = count;
    bt_table(g_table.base, g_spare.key, vehicle, none[pad], g_table.set);
    memcpy(table, g_table.set, 28);
}
static int is_down(const u8 *input, int button) { return button < B_NONE ? input[12 * button + 2] != 0 : button > B_REAR && g_rear_now >> (button - B_REAR) & 1; }
static int row_down(const u8 *input, int row) /* either of its buttons */
{
    if (!g_bt.layout || !bt_there(row)) return 0;
    return is_down(input, g_bt.map[g_bt.layout - 1][row]) || is_down(input, g_bt.more[g_bt.layout - 1][row]);
}
static int key_held(const u8 *input, int key) { return (key < 16 || (g_spare.count && key >= k_spare[g_table.pad].first && key < k_spare[g_table.pad].first + g_spare.count)) && input[12 * key + 2]; }
/* Whoever holds which of them, by Android's events: the port knows only the buttons of the game's own controller. */
static struct { volatile int device, used; volatile u64 held, tapped; } g_rears[4];
static int (*g_source)(const void *);
static int (*g_scan_code)(const void *), (*g_key_flags)(const void *);
static void rear_key(const void *event)
{
    int (*const code)(const void *) = (void *)(g_base + 0x1235670), (*const device)(const void *) = (void *)(g_base + 0x1235680), (*const action)(const void *) = (void *)(g_base + 0x1235690);
    if (g_key_flags && g_key_flags(event) & 0x400) return; /* Android's stand-in for one that nobody took */
    const int which = bt_rear_of(code(event), g_scan_code ? g_scan_code(event) : 0), from = device(event), what = action(event);
    if (!which || what > 1) return;
    int at = -1;
    for (int i = 0; i < 4 && at < 0; i++) if (g_rears[i].used && g_rears[i].device == from) at = i;
    for (int i = 0; i < 4 && at < 0; i++) if (!g_rears[i].used) at = i;
    if (at < 0) at = 3;
    g_rears[at].device = from; g_rears[at].used = 1;
    if (what) __atomic_and_fetch(&g_rears[at].held, ~(1ull << which), __ATOMIC_SEQ_CST);
    else { __atomic_or_fetch(&g_rears[at].tapped, 1ull << which, __ATOMIC_SEQ_CST); __atomic_or_fetch(&g_rears[at].held, 1ull << which, __ATOMIC_SEQ_CST); }
}
static int rear_source(const void *event)
{
    if (((int (*)(const void *))(g_base + 0x1235650))(event) == 1) rear_key(event);
    return g_source(event);
}
static volatile u64 g_rear_any; /* and anyone's, for the page of buttons */
static void (*g_buttons)(void);
static void rear_update(void)
{
    static struct { int frames; float time; u8 slow; } been[11];
    static int used; static double last;
    const char *const pads = g_base + 0x45ed7d8;
    u64 mine = 0, any = 0;
    for (int i = 0; i < 4; i++) if (g_rears[i].used) {
        const u64 is = __atomic_exchange_n(&g_rears[i].tapped, 0, __ATOMIC_SEQ_CST) | g_rears[i].held; /* a short tap counts for a frame */
        int whose = -1;
        for (int p = 0; p < 4; p++) if (*(const int *)(pads + 0x38 * p) && *(const int *)(pads + 0x38 * p + 4) == g_rears[i].device) whose = p;
        any |= is;
        if (whose < 0 || whose == g_first) mine |= is; /* they may be a device of their own */
    }
    g_rear_now = mine; g_rear_any = any;
    const double time = now();
    const float since = time - last > 0.1 ? 100.0f : (float)(time - last) * 1000.0f;
    last = time;
    const int pad = g_table.pad, count = g_table.on ? g_spare.count : 0;
    if (!count && !used) return;
    char *const input = g_base + 0x12aa0d0 + 0x100 * pad;
    const int first = k_spare[pad].first, most = count > used ? count : used, advanced = *(const u8 *)(g_base + 0x12a9fe0);
    for (int i = 0; i < most; i++) {
        char *const b = input + 12 * (first + i);
        if (i >= used) { b[3] = 0; b[8] = b[9] = -1; been[i].frames = 0; been[i].time = 0.0f; been[i].slow = 0; }
        int frames = 0, held = 0; float force = 0.0f;
        const int two[2] = { i < count ? g_bt.map[g_bt.layout - 1][g_spare.row[i]] : B_NONE, i < count ? g_bt.more[g_bt.layout - 1][g_spare.row[i]] : B_NONE };
        if (i < count && ((two[0] > B_REAR && is_down(0, two[0])) || (two[1] > B_REAR && is_down(0, two[1])))) { been[i].time += since; frames = been[i].frames = been[i].frames < 255 ? been[i].frames + 1 : 255; held = (int)been[i].time; force = 1.0f; }
        else { been[i].frames = 0; been[i].time = 0.0f; }
        for (int k = 0; k < 2; k++) if (two[k] < B_NONE) {
            const char *const r = input + 12 * two[k];
            if (!r[2] || r[3] & 1) continue; /* one that the game passes over until it is let go */
            if ((u8)r[2] > frames) frames = (u8)r[2];
            if (*(const unsigned short *)r > held) held = *(const unsigned short *)r;
            if (*(const float *)(r + 4) > force) force = *(const float *)(r + 4);
        }
        been[i].slow = (u8)(frames <= 1 ? frames : advanced && been[i].slow < 255 ? been[i].slow + 1 : been[i].slow);
        *(unsigned short *)b = (unsigned short)(held < 65535 ? held : 65535);
        b[2] = (char)frames;
        *(float *)(b + 4) = force;
        if (!frames) { b[3] = (char)(b[3] & ~1); b[9] = -1; }
        *(u8 *)(g_base + 0x14a12f0 + 16 * pad + first + i) = been[i].slow;
    }
    used = count;
}
/* Leaving a campaign level fades to black for 1.9 s, and the menus come out of it for 2 s: both take 0.2 s. The same fade goes with the
 * countdown in a lobby and with the start of a game, and stays as slow as it is there. */
static void quick_fade(void)
{
    static double before;
    char *const windows = g_base + 0x14c0a80;
    float *const black = (float *)(windows + 0x1f0);
    const double time = now(), past = time - before;
    before = time;
    if (past <= 0.0) return;
    const float by = past < 0.1 ? (float)past * (1.0f / 0.2f - 0.5f) : 0.45f;
    if (windows[0x1f4]) {
        if (windows[0x1f5] && *black < 1.0f) *black = *black + by < 1.0f ? *black + by : 1.0f;
    } else if (*black > 0.0f) {
        const char *const *const game = ((const char *const *(*)(void *))(g_base + 0x122f41c))(g_base + 0x128d2b0);
        if (*game && *(const int *)(*game + 0x10) == 3) *black = *black - by > 0.0f ? *black - by : 0.0f; /* 3: the menus */
    }
}
static void buttons_update(void) { g_buttons(); rear_update(); quick_fade(); }
/* Crouching on a button of its own also works on the run, where the game only takes it at a slow walk. */
static void own_crouch(char *user, int own, const u8 *input)
{
    static int down, crouched;
    const u8 *const map = g_bt.map[g_bt.layout > 1], *const more = g_bt.more[g_bt.layout > 1];
    int now_down = 0;
    if (own && g_bt.sprints) for (int k = 0; k < 2; k++) { const int b = k ? more[ON_CROUCH] : map[ON_CROUCH]; now_down |= !bt_has(map, more, ON_SPRINT, b) && is_down(input, b); }
    const float ahead = *(const float *)(user + 0x14), aside = *(const float *)(user + 0x18);
    if (now_down && !down && !crouched && !user[0xc0] && ahead * ahead + aside * aside >= 0.25f) user[0xc0] = 1;
    down = now_down; crouched = user[0xc0];
}
static void sights(char *user, u32 player, int unit, const char *u, int seat, int weapon, const char *tag, int kill)
{
    static struct { int moved, was, had, hit, level, mine, out, unit; int deep, clicked; double seen; float set[2], own[2]; } state[4];
    static int gradual[4]; /* pads whose trigger has been seen part of the way */
    const int pad = pad_of(player), foot = u && seat == -1 && *(const int *)(u + 0x10) == -1 && u[0x4c2] && (u8)u[0x4c2] != 2;
    const int use = g_value[SIGHTS] && foot && *(const signed char *)(u + 0x25b) == -1; /* a second gun already in hand keeps its trigger */
    short *const zoom = (short *)(user + 0x2a);
    const double time = now();
    int on = 0, gyro = 0;
    float most[2] = { 0.0f, 0.0f };
    g_sight[player].on = 0;
    if (pad > 3) return;
    if (!player) g_first = pad;
    float *const look = (float *)(g_base + 0x12aa000 + 0x34 * pad); /* how fast it turns, sideways and up; then the buttons */
    u8 *const button = (u8 *)(look + 2);
    const u8 *const input = (const u8 *)g_base + 0x12aa0d0 + 0x100 * pad;
    const int own = !player && g_bt.layout && pad < 3; /* the player's own buttons */
    if (!player && !own) own_buttons(pad, 0, 0);
    if (use && !own && button[DO_SWITCH_GRENADE] < 16) {
        if (button[DO_SWITCH_GRENADE] != DPAD_LEFT) { /* the game has just set them */
            state[player].was = button[DO_SWITCH_GRENADE]; state[player].had = button[DO_GRENADE]; state[player].hit = button[DO_MELEE];
            button[DO_SWITCH_GRENADE] = DPAD_LEFT; state[player].moved = 1;
            if (button[DO_MELEE] == (button[DO_FIRE] ^ 1)) button[DO_MELEE] = (u8)state[player].had; /* Boxer has it on the trigger that aims: it goes where its grenades were */
        }
        if (state[player].moved) button[DO_GRENADE] = (u8)state[player].was;
    } else if (state[player].moved) {
        if (button[DO_SWITCH_GRENADE] == DPAD_LEFT) button[DO_SWITCH_GRENADE] = (u8)state[player].was;
        if (button[DO_GRENADE] == state[player].was) button[DO_GRENADE] = (u8)state[player].had;
        if (state[player].hit != state[player].had && button[DO_MELEE] == state[player].had) button[DO_MELEE] = (u8)state[player].hit;
        state[player].moved = 0;
    }
    if (own) own_buttons(pad, 1, at_the_wheel(u, seat));
    if (!player) own_crouch(user, own && foot, input);
    if (state[player].unit != unit) { state[player].unit = unit; state[player].level = 0; state[player].mine = -1; state[player].out = 0; }
    if (use) {
        *(u32 *)(user + 4) &= ~(1u << 11 | 1u << 19 | 1u << 23); /* there is no left gun to fire */
        *(float *)(user + 0x20) = 0.0f;
        *(unsigned short *)(user + 8) &= (unsigned short)~0x30u; /* nor one to pick up */
        /* what is in reach was just looked up (its kind at 0x2c, 1 or 9 for a gun; 1, 2, 4, 8: pick up, swap, the same for the left
         * hand). Without the last two there is no "hold to dual wield", nor the hint that teaches it. */
        if (*(const unsigned short *)(user + 0x2c) == 1 || *(const unsigned short *)(user + 0x2c) == 9) user[0x2e] &= 3;
        const int aims = own ? g_bt.map[g_bt.layout - 1][ON_AIM] : (button[DO_FIRE] ^ 1) & 1, also = own ? g_bt.more[g_bt.layout - 1][ON_AIM] : B_NONE, trigger = also < 2 ? also : aims, other = also < 2 ? aims : also, scopes = tag ? *(const short *)(tag + 0x33e) : 0;
        const int rear = is_down(input, other), real = trigger < 2 && !rear, far = real ? pull_of(pad, trigger) : 0, clicked = key_held(input, button[DO_ZOOM]);
        if (far > 12 && far < 243) gradual[pad] = 1;
        /* not by whether the game calls it pulled: that takes a quarter of the way, and easing off a little ends it */
        const float amount = rear ? 1.0f : !real ? is_down(input, trigger) : gradual[pad] ? (float)far / 255.0f : input[12 * trigger + 2] ? *(const float *)(input + 12 * trigger + 4) : 0.0f;
        const char *const *view = ((const char *const *(*)(void *))(g_base + 0x122f41c))(g_base + 0x128c9b0);
        const int free = *view && *(const int *)(*view + 0x644 + 12 * player) == 0 && weapon != -1 && tag &&
            (((int (*)(int))*(void **)(g_base + 0x1279c70))(unit) & 1); /* own eyes, and not reloading, throwing, hitting, swapping */
        int level = state[player].level = pulled(amount, state[player].level, scopes);
        if (!level) state[player].out = state[player].deep = 0;
        if (level && clicked && !state[player].clicked) state[player].deep ^= 1;
        state[player].clicked = clicked;
        if (level == 2 && !(real && gradual[pad])) level = 1 + state[player].deep; /* on or off: the click chooses */
        if (scopes > 0) {
            if (free && state[player].mine >= 0 && *zoom == -1 && !clicked) state[player].out = 1; /* shot out of the scope: pull again */
            const int want = !free || state[player].out ? -1 : level - 1;
            *zoom = (short)(want < scopes ? want : scopes - 1);
            user[0xc4] = 0; /* the stick's click has no part in it now */
            state[player].mine = *zoom;
            on = *zoom >= 0;
        } else {
            state[player].mine = -1;
            on = free && level && kill != 35 && kill != 36 && *(const float *)(tag + 0x34c) >= 5.0f; /* not for blades, hammers, things to carry */
            if (on) { *zoom = -1; user[0xc4] = 0; }
        }
        const int close = on && scopes <= 0;
        if (close) {
            char *const *hands = ((char *const *(*)(void *))(g_base + 0x122f41c))(g_base + FIRST_PERSON);
            g_sight[player].zoom = kill >= 5 && kill <= 8 ? SIGHTS_PISTOL : SIGHTS_LONG;
            g_sight[player].kill = kill; g_sight[player].tag = tag;
            g_sight[player].hands = hands && *hands ? *hands + 0x2430 * (u64)player : 0;
        }
        g_sight[player].on = on;
        gyro = on && tag && g_value[GYRO_WHEN];
        on = close;
    } else state[player].mine = -1;
    if (!player) {
        if (!gyro && g_value[GYRO_WHEN] == ALWAYS) gyro = looks(user, player, u);
        if (gyro) seat_pace(u, seat, most);
        aim_by_gyro(user, gyro, tag, *zoom, time, most);
    }
    float dt = (float)(time - state[player].seen), ease = g_sight[player].ease;
    state[player].seen = time;
    dt = dt > 0.0f && dt < 0.1f ? dt : 0.0f;
    ease = on ? (ease + 6.0f * dt < 1.0f ? ease + 6.0f * dt : 1.0f) : (ease - 8.0f * dt > 0.0f ? ease - 8.0f * dt : 0.0f);
    g_sight[player].ease = ease;
    g_reticle[player] = (1.0f - (1.0f - SIGHTS_RETICLE) * ease * ease * (3.0f - 2.0f * ease)) * g_open[player] * (*zoom < 0 ? (float)g_value[RETICLE] / 100.0f : 1.0f); /* through a scope it belongs to the scope */
    /* the stick turns slower by as much as things look closer; the player's own speed is kept aside meanwhile */
    const float slower = 1.0f + (g_sight[player].zoom - 1.0f) * ease * ease * (3.0f - 2.0f * ease);
    for (int i = 0; i < 2; i++) {
        if (look[i] != state[player].set[i]) state[player].own[i] = look[i];
        state[player].set[i] = ease > 0.0f ? state[player].own[i] / slower : state[player].own[i];
        if (look[i] != state[player].set[i]) look[i] = state[player].set[i];
    }
}
/* A player's field of view: the setting, a little more while sprinting, less in the sights. */
static float tall(float half) { return atan_(0.75f * tan_(half)); } /* half the view's height, from half its width at 4:3 */
static void see(u32 player, float sprinting)
{
    const float wide = (float)g_value[FOV] / 70.0f * (1.0f + SPRINT_VIEW * sprinting), ease = g_sight[player].ease;
    g_eyes[player].sprint = sprinting;
    if (!(ease > 0.0f)) { g_eyes[player].scale = wide; g_eyes[player].gun = 1.0f; return; }
    const float half = wide * 0.610865238f, close = 1.0f + (g_sight[player].zoom - 1.0f) * ease * ease * (3.0f - 2.0f * ease); /* 35 degrees */
    const float now_half = half < 1.1f ? atan_(tan_(half) / close) : half / close;
    g_eyes[player].scale = now_half / 0.610865238f;
    g_eyes[player].gun = half < 1.1f ? tall(half) / tall(now_half) : 1.0f; /* the gun is not magnified with the world */
}
/* The first person camera looks through a character's eyes: how wide, by whose they are (hook_eyes, cap.s). */
__attribute__((visibility("hidden"))) float eyes(int unit)
{
    for (int i = 0; i < 4; i++) if (unit != -1 && g_own[i][0] == unit && g_eyes[i].scale > 0.0f) return g_eyes[i].scale;
    return g_pad->fp_scale;
}
/* The gun is drawn with a part of the view (hook_held, cap.s). Its camera is inside the view of the player it is for. */
__attribute__((visibility("hidden"))) float held(const char *camera, float part)
{
    enum { CAMERA = 0x6b8, FROM = 0x298, USER = 0x2a04 };
    const char *const view = camera - CAMERA;
    if (*(const char *const *)(camera + FROM) != view + 8) return part;
    const u32 user = *(const u32 *)(view + USER);
    if (user > 3) return part;
    g_eyes[user].drawn = part;
    return g_eyes[user].gun > 0.0f ? part * g_eyes[user].gun : part;
}
static void sprint(char *user, u32 player, int unit, const char *u, int seat)
{
    static struct { int unit, down, armed, on; double full, until, steady, began, seen; float wide; } state[4];
    unsigned short *const rise = (unsigned short *)(user + 0x68);
    const double time = now();
    const int mode = u && seat == -1 && *(const int *)(u + 0x10) == -1 ? (u8)u[0x4c2] : 0; /* 1: on foot, 2: flying in Forge */
    if (!mode || mode == 2) state[player].unit = 0;
    else {
        const u32 pad = (u32)pad_of(player);
        const u8 *input = (const u8 *)g_base + 0x12aa0d0 + 0x100 * (pad & 3);
        const u8 *const map = !player && g_bt.layout && pad < 3 ? g_bt.map[g_bt.layout - 1] : 0;
        const u32 key = input[0xcd]; /* the button for crouching, or its own */
        const int down = pad < 4 && (map ? row_down(input, ON_SPRINT) : key < 16 && input[12 * (u64)key + 2]);
        if (state[player].unit != unit) { state[player].unit = unit; state[player].down = 1; state[player].armed = state[player].on = 0; state[player].full = -10.0; }
        const float ahead = *(const float *)(user + 0x14), aside = *(const float *)(user + 0x18), off = aside < 0.0f ? -aside : aside;
        const u32 busy = 1u | 1u << 5 | 1u << 6 | 1u << 11 | 1u << 18 | 1u << 19 | 1u << 23 | 1u << 28; /* crouch, melee, the triggers, throw */
        const int crouched = *(const u32 *)(user + 4) & 1, free = g_value[SPRINT] && !g_sight[player].on && *(const short *)(user + 0x2a) == -1 && !(*(const u32 *)(user + 4) & (busy & ~1u));
        const int forward = ahead >= 0.5f && off <= ahead;
        if (ahead >= 0.7f && off <= ahead) state[player].full = time;
        if (down && !state[player].down) {
            if (!state[player].on) state[player].armed = forward || time - state[player].full < SLIP;
            else if (time - state[player].began > 0.2) state[player].on = state[player].armed = 0; /* clicked again */
        }
        if (down && state[player].armed) state[player].until = time + SLIP;
        if (state[player].armed && time > state[player].until) state[player].armed = 0;
        if (!free) state[player].armed = state[player].on = 0;
        else if (state[player].armed && forward && !crouched) { if (!state[player].on) state[player].began = time; state[player].on = 1; state[player].armed = down; state[player].steady = time; }
        if (state[player].on) {
            if (forward) state[player].steady = time;
            else if (time - state[player].steady > (ahead > 0.1f && off <= 1.5f * ahead ? 0.25 : 0.12)) state[player].on = 0;
            if (crouched && !down) state[player].on = 0;
        }
        state[player].down = down;
        *rise = (unsigned short)((*rise & ~3u) | (state[player].on ? 1u : g_sight[player].on ? 2u : 0u)); /* the shoulder buttons are "up" and "down" too */
    }
    float dt = (float)(time - state[player].seen), wide = state[player].wide; /* the view widens a little, and comes back */
    state[player].seen = time;
    dt = dt > 0.0f && dt < 0.1f ? dt : 0.0f;
    const float want = mode && mode != 2 && state[player].unit && state[player].on ? 1.0f : 0.0f, step = dt * (want > 0.0f ? 5.0f : 8.0f); /* up again faster: shooting brings it up */
    if (wide == want && !(wide > 0.0f)) { see(player, 0.0f); return; }
    wide = wide < want ? (wide + step < want ? wide + step : want) : (wide - step > want ? wide - step : want);
    state[player].wide = wide;
    const float ease = wide * wide * (3.0f - 2.0f * wide);
    char *const *hands = ((char *const *(*)(void *))(g_base + 0x122f41c))(g_base + FIRST_PERSON);
    g_bob[player].hands = hands && *hands ? *hands + 0x2430 * (u64)player : 0;
    g_bob[player].more = (SPRINT_BOB - 1.0f) * ease;
    g_bob[player].low = ease;
    g_pace[player] = 1.0f + (SPRINT_PACE - 1.0f) * ease;
    see(player, ease);
}
/* Each tick, before it works out the speed, the game turns a character's stick input toward where the body faces and clears its
 * vertical part, which is the "up" signal. hook_clear (cap.s) sees it just before that, on every machine alike, and keeps here
 * whether each player is sprinting (1) or aiming (2). */
__attribute__((visibility("hidden"))) u8 g_sprints[16];
/* A player's running speed, as the game has just worked it out for a character on foot. */
__attribute__((visibility("hidden"))) float sprint_scale(const char *u, float speed)
{
    const int player = *(const int *)(u + 0x17c);
    if (player != -1 && g_sprints[player & 15] == 2) return speed * SIGHTS_SPEED;
    if (player == -1 || g_sprints[player & 15] != 1 || !(*(const float *)(u + 0x1f0) > 0.0f)) return speed;
    for (int i = 0; i < 3; i++) g_runner[player & 15].at[i] = *(const float *)(u + 0x54 + 4 * i);
    g_runner[player & 15].when = now();
    return speed * SPRINT_SPEED;
}
/* ---- truer and further in the sights ----
 * Every machine in a game works out every shot, and they all have to come to the same: so this goes by g_sprints, which they all
 * have, and not by the setting or by this device's own trigger. */
#define SIGHTS_SPREAD 0.7f /* also in more_cone, more.s */
#define SIGHTS_RANGE 1.3f  /* also in more_range */
static int unit_in_sights(int unit) /* on foot */
{
    const char *const *globals = ((const char *const *(*)(void *))(g_base + 0x122f41c))(g_base + 0x12d5f90);
    const char *headers = *globals ? *(const char *const *)(*globals + 0x48) : 0;
    if (unit == -1 || !headers || headers[(u64)(unit & 0xffff) * 16 + 3] != 0) return 0; /* 0: a character */
    const char *u = object_memory(headers, unit);
    const int player = *(const int *)(u + 0x17c);
    return player != -1 && *(const short *)(u + 0x246) == -1 && g_sprints[player & 15] == 2;
}
static int in_sights(const char *weapon) { return unit_in_sights(*(const int *)(weapon + 0x16c)); } /* its holder */
/* Aim assist reaches as much further as the bullets do, and with it the red reticle, which shows where it does. `help` is what the
 * game has worked out for the gun and its scope: at 2 and 3 how far it pulls shots and from where on less, at 5 and 6 the same for slowing the stick. */
static int aim_help(int unit, u8 flags, short zoom, float *help)
{
    const int is = ((int (*)(int, u8, short, float *))(g_base + 0x88d798))(unit, flags, zoom, help); /* the two calls that matter go straight there: bots_help, bots.s */
    if (!(is & 1) || !unit_in_sights(unit)) return is;
    if (help[2] < 1000.0f) { help[2] *= SIGHTS_RANGE; help[3] *= SIGHTS_RANGE; } /* else it is a lock-on, which has no end */
    help[5] *= SIGHTS_RANGE; help[6] *= SIGHTS_RANGE;
    return is;
}
/* ---- the Magnum: up to 5 shots a second, less true the faster ----
 * A tick is 1/30 s. The next shot can come `recovery` and 2 ticks after the last, which was 14 and is now 6. What a shot adds is
 * gone after the old 14, so at the old pace nothing has changed; at 6 all of it stays, and the sixth shot in a row strays the
 * most. Goes by the game's own time and is always on, so every machine in a game comes to the same. */
enum { MAGNUM = 5, WAS_RECOVERY = 12, NOW_RECOVERY = 4, WAS_GAP = WAS_RECOVERY + 2, NOW_GAP = NOW_RECOVERY + 2 };
#define MAGNUM_SECONDS (4.001f / 30.0f) /* the game rounds down */
#define MAGNUM_STEP 0.2f
#define MAGNUM_MOST (3.0f * DEG)
static struct { const char *weapon; int last; float level; } g_magnums[32]; /* `level`: what the last shot had, of 1 */
static float magnum_level(float level, int since) /* of a shot this many ticks after one with `level` */
{
    const float kept = since < 0 || since >= WAS_GAP ? 0.0f : since <= NOW_GAP ? 1.0f : (float)(WAS_GAP - since) / (float)(WAS_GAP - NOW_GAP);
    const float next = kept * (level + MAGNUM_STEP);
    return next < 1.0f ? next : 1.0f;
}
static float magnum_shot(const char *weapon) /* the game has noted the shot's time by now */
{
    const int time = *(const int *)(weapon + 0x268);
    int at = 0;
    for (int i = 0; i < 32; i++) {
        if (g_magnums[i].weapon == weapon) { at = i; break; }
        if (!g_magnums[i].weapon || (g_magnums[at].weapon && g_magnums[i].last < g_magnums[at].last)) at = i;
    }
    if (g_magnums[at].weapon != weapon) { g_magnums[at].weapon = weapon; g_magnums[at].last = -1000; g_magnums[at].level = 0.0f; }
    if (g_magnums[at].last != time) { g_magnums[at].level = magnum_level(g_magnums[at].level, time - g_magnums[at].last); g_magnums[at].last = time; }
    return g_magnums[at].level;
}
static float magnum_now(const char *weapon, int time) /* what a shot now would have */
{
    for (int i = 0; i < 32; i++) if (g_magnums[i].weapon == weapon) return magnum_level(g_magnums[i].level, time - g_magnums[i].last);
    return 0.0f;
}
/* Its firing animation is 16 frames, made for the old pace. It is played twice as fast, and up to three times the closer together the
 * last two shots were. limit_fire keeps the speed for the gun in each hand, finish_pose sets it on the animation that plays. */
#define MAGNUM_SLOW 2.0f
#define MAGNUM_FAST 3.0f
static float g_fire_speed[4][2]; /* 0: not a Magnum */
static float fire_speed(int gap) /* ticks */
{
    if (gap <= 0 || gap >= WAS_GAP) return MAGNUM_SLOW;
    if (gap <= NOW_GAP) return MAGNUM_FAST;
    return MAGNUM_SLOW + (MAGNUM_FAST - MAGNUM_SLOW) * (float)(WAS_GAP - gap) / (float)(WAS_GAP - NOW_GAP);
}
static void find_magnums(int player, const char *headers, const char *u)
{
    static struct { int weapon, last, gap; } was[4][2];
    for (int hand = 0; hand < 2; hand++) {
        const int slot = u ? *(const signed char *)(u + 0x25a + hand) : -1, weapon = slot >= 0 && slot < 4 ? *(const int *)(u + 0x260 + slot * 4) : -1;
        const char *w = weapon == -1 ? 0 : object_memory(headers, weapon);
        if (!w || barrel_type(tag_get(*(const unsigned short *)w)) != MAGNUM) { g_fire_speed[player][hand] = 0.0f; was[player][hand].weapon = -1; continue; }
        const int fired = *(const int *)(w + 0x268);
        if (was[player][hand].weapon != weapon) { was[player][hand].weapon = weapon; was[player][hand].last = fired; was[player][hand].gap = 0; }
        else if (was[player][hand].last != fired) { was[player][hand].gap = fired - was[player][hand].last; was[player][hand].last = fired; }
        g_fire_speed[player][hand] = fire_speed(was[player][hand].gap);
    }
}
/* Shortens the recovery in the loaded map. */
static void fast_magnum(void)
{
    static u32 seen; static float *at;
    const u32 key = map_key(), *header = *(const u32 *const *)(g_base + 0x142d978);
    const char *instances = *(const char *const *)(g_base + 0x142d980);
    if (!key || !header || !instances || header[2] > 0x10000u) return;
    if (key != seen) {
        const char *groups = tag_memory(header[1]);
        at = 0;
        for (u32 i = 0; i < header[2] && !at; i++) {
            const unsigned short group = *(const unsigned short *)(instances + (u64)i * 8);
            if (group >= header[0] || *(const u32 *)(groups + (u64)group * 16) != 0x77656170u) continue; /* weap */
            const char *weapon = tag_get(i);
            if (weapon && barrel_type(weapon) == MAGNUM) at = (float *)(tag_memory(*(const u32 *)(weapon + 0x460)) + 0x20);
        }
        seen = key;
    }
    if (at && *at == 0.4f && !store_number(at, MAGNUM_SECONDS)) at = 0;
}
static float fire_speed_of(int player, int hand) { return g_fire_speed[player][hand]; }
static int held_by(const char *weapon) /* 1 a player, 0 somebody else, -1 nobody */
{
    const int unit = *(const int *)(weapon + 0x16c);
    const char *const *globals = ((const char *const *(*)(void *))(g_base + 0x122f41c))(g_base + 0x12d5f90);
    const char *headers = *globals ? *(const char *const *)(*globals + 0x48) : 0;
    if (unit == -1 || !headers || headers[(u64)(unit & 0xffff) * 16 + 3] != 0) return -1;
    return *(const int *)(object_memory(headers, unit) + 0x17c) != -1;
}
struct strays { float least, most; };
__attribute__((visibility("hidden"))) struct strays spread(const char *weapon, float least, float most)
{
    if (barrel_type(tag_get(*(const unsigned short *)weapon)) == MAGNUM) {
        const int who = held_by(weapon);
        /* Whole ticks carried over here are added to the coming recovery: anybody but a player shoots as slowly as before. */
        if (!who) *(float *)(weapon + 0x1dc) += (float)(WAS_RECOVERY - NOW_RECOVERY);
        else if (who > 0 && most < MAGNUM_MOST) most += magnum_shot(weapon) * (MAGNUM_MOST - most);
    }
    const float part = in_sights(weapon) ? SIGHTS_SPREAD : 1.0f;
    return (struct strays){ least * part, most * part };
}
/* A bullet that was just made. It keeps the distance at which it has lost all its force (only the Shotgun and the Mauler have
 * such a thing; the others end there); how far it goes is looked up on the way, by a mark. */
__attribute__((visibility("hidden"))) void born(int bullet, const char *weapon)
{
    if (!in_sights(weapon)) return;
    const char *const *globals = ((const char *const *(*)(void *))(g_base + 0x122f41c))(g_base + 0x12d5f90);
    char *b = (char *)object_memory(*(const char *const *)(*globals + 0x48), bullet);
    *(u32 *)(b + 0x160) |= 1u << 30;
    *(float *)(b + 0x1c0) *= SIGHTS_RANGE;
}
/* ---- a reticle that shows how far shots stray ----
 * Halo's automatic guns lose accuracy while they fire, each at its own pace, but do not show it. How far along a barrel is (0 to 1)
 * is with the gun; the angles are in the map. This is what the game does for each shot (0xae8658), and `spread` after it. */
#define GROWTH_PER_DEGREE 0.32f /* for every gun alike */
static float strayed(const char *headers, const char *u, int seat, int slot, int time) /* degrees more than this gun at its best */
{
    int weapon = -1, dual = 0;
    const int parent = *(const int *)(u + 0x10);
    if (seat != -1 && parent != -1 && headers[(u64)(parent & 0xffff) * 16 + 3] == 1 && *(const u32 *)(headers + (u64)(parent & 0xffff) * 16 + 12)) { /* a vehicle with a gun */
        const char *v = object_memory(headers, parent);
        const int at = *(const signed char *)(v + 0x25a);
        if (at >= 0 && at < 4) weapon = *(const int *)(v + 0x260 + at * 4);
    }
    if (weapon == -1) {
        if (slot >= 0 && slot < 4) weapon = *(const int *)(u + 0x260 + slot * 4);
        dual = *(const signed char *)(u + 0x25b) != -1;
    }
    if (weapon == -1 || !*(const u32 *)(headers + (u64)(weapon & 0xffff) * 16 + 12)) return 0.0f;
    const char *w = object_memory(headers, weapon), *tag = tag_get(*(const unsigned short *)w);
    const int barrels = tag ? *(const int *)(tag + 0x45c) : 0;
    const u32 at = tag ? *(const u32 *)(tag + 0x460) : 0;
    if (barrels < 1 || barrels > 8 || !at) return 0.0f;
    const float *b = (const float *)tag_memory(at);
    const float best = b[0x80 / 4], least = dual && b[0x68 / 4] != 0.0f ? b[0x68 / 4] : best, most = dual && b[0x6c / 4] != 0.0f ? b[0x6c / 4] : b[0x84 / 4];
    float now_ = least + (most - least) * clamp(*(const float *)(w + 0x1d0), 0.0f, 1.0f);
    if (barrel_type(tag) == MAGNUM && now_ < MAGNUM_MOST) now_ += magnum_now(w, time) * (MAGNUM_MOST - now_);
    const int who = *(const int *)(u + 0x17c);
    if (seat == -1 && who != -1 && g_sprints[who & 15] == 2) now_ *= SIGHTS_SPREAD; /* as in_sights has it */
    return now_ > best ? (now_ - best) / DEG : 0.0f;
}
static void grow(u32 player, float degrees)
{
    static double seen[4];
    const double time = now();
    const float dt = (float)(time - seen[player]), want = g_value[GROWTH] ? 1.0f + GROWTH_PER_DEGREE * degrees : 1.0f;
    seen[player] = time;
    g_open[player] += (want - g_open[player]) * (dt > 0.0f && dt < 0.04f ? 25.0f * dt : 1.0f); /* the game counts in steps of 1/30 s */
}
/* ---- the assault rifle's pause after its first bullet ----
 * Only this device's own trigger is touched, before the game reads it, so co-op, system link and films stay in step. */
__attribute__((visibility("hidden"))) void limit_fire(char *user, int time, u32 player)
{
    enum { UP, FIRST, PAUSE, AUTO };
    static struct { int phase, weapon, seen; } state[4];
    fast_magnum();
    aim_style();
    if (player > 3) return;
    u32 *flags = (u32 *)(user + 4);
    int *phase = &state[player].phase;
    const int unit = *(int *)user;
    if (unit == -1) { grow(player, 0.0f); for (int i = 0; i < 5; i++) g_own[player][i] = -1; *phase = UP; g_hand[player] = -1; g_kind[player] = -1; light_button(player, time, flags, -1, 0, 0, 0); sights(user, player, -1, 0, -1, -1, 0, -1); see(player, 0.0f); return; }
    const char *const *globals = ((const char *const *(*)(void *))(g_base + 0x122f41c))(g_base + 0x12d5f90);
    const char *headers = *globals ? *(const char *const *)(*globals + 0x48) : 0;
    const char *u = headers && *(const u32 *)(headers + (u64)(unit & 0xffff) * 16 + 12) ? object_memory(headers, unit) : 0;
    g_own[player][0] = unit;
    for (int i = 0; i < 4; i++) g_own[player][i + 1] = u ? *(const int *)(u + 0x260 + i * 4) : -1;
    const int slot = u ? *(const signed char *)(u + 0x25a) : -1, seat = u ? *(const short *)(u + 0x246) : -1;
    const int weapon = slot >= 0 && slot < 4 && seat == -1 ? *(const int *)(u + 0x260 + slot * 4) : -1;
    const u32 held_tag = weapon == -1 ? 0 : *(const unsigned short *)object_memory(headers, weapon);
    g_hand[player] = weapon;
    light_button(player, time, flags, unit, u, held_tag, weapon == -1 ? 0 : tag_get(held_tag));
    const int kill = weapon == -1 ? -1 : barrel_type(tag_get(held_tag));
    g_kind[player] = kill;
    g_bob[player].pistol = kill >= 5 && kill <= 8; /* magnum, plasma pistol, needler, mauler */
    find_magnums((int)player, headers, u);
    grow(player, u ? strayed(headers, u, seat, slot, time) : 0.0f);
    sights(user, player, unit, u, seat, weapon, weapon == -1 ? 0 : tag_get(held_tag), kill);
    sprint(user, player, unit, u, seat);
    if (!(*flags & (1u << 18))) { *phase = UP; return; } /* trigger up */
    if (*phase == AUTO) return;
    if (!u || !g_value[TAP]) { *phase = AUTO; return; }
    if (weapon == -1) { *phase = AUTO; return; }
    const char *w = object_memory(headers, weapon);
    ensure_scanned();
    const u32 tag = *(const unsigned short *)w;
    if (!is_rifle(tag)) { *phase = AUTO; return; }
    const int fired = *(const int *)(w + 0x268);
    if (*phase == UP) { *phase = FIRST; state[player].weapon = weapon; state[player].seen = fired; }
    if (state[player].weapon != weapon) { *phase = AUTO; return; } /* swapped guns with the trigger held */
    if (*phase == FIRST && fired != state[player].seen) *phase = PAUSE;
    if (*phase != PAUSE) return;
    if (time < fired || time - fired >= TAP_TICKS) { *phase = AUTO; return; }
    *flags &= ~(1u << 18);
    *(float *)(user + 0x1c) = 0.0f;
}
extern void hook_cap(void), hook_loop(void), hook_tab(void), hook_fire(void), hook_mix(void), hook_simple(void), hook_speed(void), hook_delay(void), hook_clear(void), hook_bob(void);
extern void hook_settle(void), hook_pose(void), hook_reticle(void), hook_shot(void), hook_spread(void), hook_born(void), hook_unlock(void), hook_dress(void), hook_name(void), hook_next(void), hook_sway(void), hook_first(void), hook_team(void), hook_keep(void), hook_gpu(void), hook_due(void), hook_ready(void), hook_felt(void), hook_eyes(void), hook_held(void); /* from more.s */
static int original_count(int category) { return ((int (*)(int))ORIG(0))(category); }
static int hook_count(int category)
{
    int n = original_count(category);
    for (int i = 0; i < COUNT; i++) n += k_rows[i].page == category && category >= 0;
    return n;
}
static int own_row(int category, int index)
{
    if (category < 0) return -1;
    int at = index - original_count(category);
    for (int i = 0; at >= 0 && i < COUNT; i++) if (k_rows[i].page == category && at-- == 0) return i;
    return -1;
}
/* One step up or down. Lists wrap when `wrap`; returns whether the value changed. */
static int missing(int row) { return row == DEVICE ? !g_motor : row == RUMBLE && g_usb < 0 && !g_moving; } /* nothing there to set */
static int step_row(int r, int step, int wrap)
{
    if (missing(r)) return 0;
    int v = g_value[r] + (step < 0 ? -k_rows[r].step : k_rows[r].step);
    if (v < k_rows[r].low) v = wrap ? k_rows[r].high : k_rows[r].low;
    if (v > k_rows[r].high) v = wrap ? k_rows[r].low : k_rows[r].high;
    if (r == WEAPON && v > 0 && v < WEAPON_LEAST) v = step < 0 ? 0 : WEAPON_LEAST;
    if (v == g_value[r]) return 0;
    g_value[r] = v;
    publish();
    save();
    if (r == VIBRATE) buzz(v);
    else if (r == DEVICE || r == RUMBLE) buzz(r == DEVICE ? BY_DEVICE : BY_CONTROLLER);
    return 1;
}
static int hook_read(int category, int index, int focused, int slot, int capturing, row_t *row)
{
    const int r = own_row(category, index);
    if (r < 0) return ((int (*)(int, int, int, int, int, row_t *))ORIG(1))(category, index, focused, slot, capturing, row);
    __builtin_memset(row, 0, sizeof *row);
    row->arg = 0x7000 + r;
    row->enabled = 1;
    put(row->text, sizeof row->text, k_rows[r].label);
    put(row->hint, sizeof row->hint, k_rows[r].about);
    if (r == FLASH) put(row->detail, sizeof row->detail, g_value[r] == 0 ? "Original" : "Realistic");
    else if (r == METER) put(row->detail, sizeof row->detail, g_value[r] == 2 ? "FPS + Graph" : g_value[r] ? "FPS" : "Off");
    else if (r == GROWTH || r == CENTER || r == ARMOR) put(row->detail, sizeof row->detail, g_value[r] ? "On" : "Off");
    else if (r == WEAPON && !g_value[r]) put(row->detail, sizeof row->detail, "Scales with FOV");
    else {
        if (r == DISTANT && !g_value[r]) { put(row->detail, sizeof row->detail, "Off"); return 1; }
        put_int(row->detail, sizeof row->detail, r == GUNS ? g_value[r] / 100 : r == WEAPON ? 10 * g_value[r] : g_value[r]);
        put(row->detail, sizeof row->detail, r == FOV ? "" : r == GUNS || r == DISTANT ? "x" : "%");
    }
    return 1;
}
static int hook_change(int category, int index, int step)
{
    const int r = own_row(category, index);
    if (r < 0) return ((int (*)(int, int, int))ORIG(2))(category, index, step);
    return step_row(r, step, r == FLASH || r == METER || r == GROWTH || r == CENTER || r == ARMOR);
}

/* ---- the bots' levels ----
 * The game has five difficulties for bots, and on nearly all of them they hardly ever miss: what a level changes is how fast they are
 * and what they know. Here there are eight, each with one of the game's five and an aim of its own. The game keeps its five, for each
 * bot and for all (g_base + 0x265c5e0); which of ours it stands for is kept here. These come before the game's own answers to the
 * lobby's menus (bots.s). Only the host of a game moves its bots, so only the host's levels count. */
#define BOTS_ORIG(k) (g_base + 0xf95698 + 28 * (k) + 20)
enum { BOTS_PAGE = 0x1000, EACH_PAGE = 0x1001, FOR_ALL = 0x1001, FOR_ONE = 0x1010, BOTS = 15, ITS_VALUE = 0x10a, ITS_NAME = 0x29c, ITS_ABOUT = 0x29e, LEVELS = 8 };
static const struct { const char *name, *big; int game; float sway; const char *about; } k_levels[LEVELS] = { /* sway: times the game's own */
    { "Recruit", "RECRUIT", 0, 10.0f, "Slow to react, and they miss most of their shots. Good for a first game or for practice." },
    { "Easy", "EASY", 0, 4.0f, "Slow to react. They hit you up close, but rarely from far away." },
    { "Casual", "CASUAL", 1, 7.0f, "They play like Normal, but miss about half of their shots from far away." },
    { "Normal", "NORMAL", 1, 4.7f, "A fair fight. They use grenades and play for the objective, and miss now and then." },
    { "Heroic", "HEROIC", 2, 6.5f, "Quick and well coordinated, with good aim." },
    { "Legendary", "LEGENDARY", 3, 8.0f, "Very quick, and they seldom miss. They work together and go for the best weapons." },
    { "Mythic", "MYTHIC", 4, 4.0f, "React at once, and hardly ever miss." },
    { "Nightmare", "NIGHTMARE", 4, 1.0f, "Like Mythic, with perfect aim." } };
static const u8 k_usual[5] = { 1, 3, 4, 5, 6 }; /* for each of the game's five */
static int g_own_level[BOTS]; /* for each bot that has its own; the one for all is kept with the settings */
struct bot { u8 active; int id, difficulty, team; u8 custom; unsigned short name[16]; };
static struct bot *bots(void) { _Static_assert(sizeof(struct bot) == 0x34, "bot"); return (struct bot *)(g_base + 0x265c5f0); }
static void bots_ready(void) { ((void (*)(void))(g_base + 0xf8efd4))(); }
static int fits(int level, int game) { return level >= 0 && level < LEVELS && k_levels[level].game == game ? level : k_usual[game < 0 ? 0 : game > 4 ? 4 : game]; }
static int level_for_all(void) { return fits(g_value[LEVEL], *(const int *)(g_base + 0x265c5e8)); }
static int level_of(const struct bot *b)
{
    const long at = b - bots();
    return b->custom && at >= 0 && at < BOTS ? fits(g_own_level[at], b->difficulty) : fits(g_value[LEVEL], b->difficulty);
}
static int say(unsigned short *out, int room, const char *text)
{
    if (!out || room <= 0) return 0;
    int i = 0;
    for (; text[i] && i < room - 1; i++) out[i] = (u8)text[i];
    out[i] = 0;
    return 1;
}
static int say_default(unsigned short *out, int room, int about)
{
    char text[64] = "";
    put(text, sizeof text, about ? "Use the default Bot Difficulty (" : "Default ("); put(text, sizeof text, k_levels[level_for_all()].name); put(text, sizeof text, about ? ")." : ")");
    return say(out, room, text);
}
static int bots_text(int page, const void *game, int row, int what, unsigned short *out, int room)
{
    bots_ready();
    if (what == ITS_VALUE || what == ITS_ABOUT) {
        if (page == BOTS_PAGE && row == 1) return say(out, room, what == ITS_VALUE ? k_levels[level_for_all()].name : k_levels[level_for_all()].about);
        const int at = page == EACH_PAGE ? ((int (*)(int))(g_base + 0xf95048))(row) : -1; /* which bot */
        if (at >= 0 && at < BOTS) {
            const struct bot *const b = bots() + at;
            return what == ITS_VALUE && !b->custom ? say_default(out, room, 0) : say(out, room, what == ITS_VALUE ? k_levels[level_of(b)].name : k_levels[level_of(b)].about);
        }
    }
    return ((int (*)(int, const void *, int, int, unsigned short *, int))BOTS_ORIG(0))(page, game, row, what, out, room) & 1;
}
static int bots_setting(int page, const void *game, int row, int *setting, int *list, int *chosen)
{
    int which = -1;
    if (!(((int (*)(int, const void *, int, int *, int *, int *))BOTS_ORIG(1))(page, game, row, &which, list, chosen) & 1)) return 0;
    if (setting) *setting = which;
    if (chosen && which == FOR_ALL) *chosen = level_for_all();
    else if (chosen && which >= FOR_ONE && which < FOR_ONE + BOTS && bots()[which - FOR_ONE].custom) *chosen = 1 + level_of(bots() + which - FOR_ONE);
    return 1;
}
static int bots_choice(int setting, int choice, int what, unsigned short *out, int room)
{
    const int one = setting >= FOR_ONE && setting < FOR_ONE + BOTS;
    if (setting != FOR_ALL && !one) return ((int (*)(int, int, int, unsigned short *, int))BOTS_ORIG(2))(setting, choice, what, out, room) & 1;
    bots_ready();
    if (choice < 0 || choice >= LEVELS + one || (what != ITS_NAME && what != ITS_ABOUT)) return 0;
    if (one && !choice) return say_default(out, room, what == ITS_ABOUT);
    return say(out, room, what == ITS_NAME ? k_levels[choice - one].name : k_levels[choice - one].about);
}
static int bots_set(int setting, int choice)
{
    typedef int (*set_fn)(int, int);
    const int one = setting >= FOR_ONE && setting < FOR_ONE + BOTS, level = choice - one;
    if ((setting != FOR_ALL && !one) || (one && !choice)) return ((set_fn)BOTS_ORIG(3))(setting, choice) & 1;
    if (level < 0 || level >= LEVELS) return 0;
    if (one) g_own_level[setting - FOR_ONE] = level;
    else if (g_value[LEVEL] != level) { g_value[LEVEL] = level; save(); }
    return ((set_fn)BOTS_ORIG(3))(setting, k_levels[level].game + one) & 1;
}
__attribute__((visibility("hidden"))) int bot_first(void) { return k_levels[g_value[LEVEL]].game; } /* the game's own for all, as the lobby is first set up */
__attribute__((visibility("hidden"))) const char *bot_name(const struct bot *b) { return k_levels[level_of(b)].big; }
__attribute__((visibility("hidden"))) char *g_next; /* where hook_next goes on */
__attribute__((visibility("hidden"))) int bot_next(struct bot *b)
{
    const int level = (level_of(b) + 1) % LEVELS;
    const long at = b - bots();
    if (at >= 0 && at < BOTS) g_own_level[at] = level;
    b->custom = 1;
    return k_levels[level].game;
}
/* The box for one player moves a bot on to the next team. The game goes back and forth between the first two; here it goes through
 * all that the map has for the kind of game, as the lobby does for players. */
static int teams_here(void)
{
    const void *const game = ((const void *(*)(void))(g_base + 0xa4efc0))();
    const int map = ((int (*)(void))(g_base + 0xa4f090))();
    const int most = game && map != -1 ? ((int (*)(const void *, int))(g_base + 0x8f7588))(game, map) : 2;
    return !most ? 8 : most < 2 ? 2 : most > 8 ? 8 : most; /* none: the map is not known, and the lobby lets players choose from all */
}
__attribute__((visibility("hidden"))) void bot_team(struct bot *b) { b->team = b->team < 0 ? 0 : (b->team + 1) % teams_here(); }
/* Another map or game may have fewer teams: the game would then move such a bot, and the lobby move it back, over and over. */
__attribute__((visibility("hidden"))) int bot_keep(struct bot *b)
{
    const int count = teams_here();
    if (b->team < 0 || b->team >= count) b->team = b->team < 0 ? 0 : b->team % count;
    return b->team;
}
/* In a game a bot is known by its player's number, which the lobby gave it: "H3BOT", 1, and which one it is. */
__attribute__((visibility("hidden"))) float bot_sway(const u8 *player, int difficulty, float sway)
{
    static const u8 mark[6] = { 'H', '3', 'B', 'O', 'T', 1 };
    int level = fits(-1, difficulty), same = 1;
    for (int i = 0; i < 6; i++) same &= player[8 + i] == mark[i];
    const int at = player[15] - 1;
    if (same && at >= 0 && at < BOTS && bots()[at].active && bots()[at].difficulty == difficulty) level = level_of(bots() + at);
    return sway * k_levels[level].sway;
}

/* ---- soft edges while aiming ----
 * The finished picture is blurred by the routine that makes the backdrop of the pause menu, and laid over itself in a mesh that is
 * clear in the middle and solid at the rim, by the one that draws the menus' pictures. All of it goes as the menus do it (0x9bd370),
 * just before the first of the heads-up display, which stays sharp. The game reaches that through a table, where ours goes in. */
#define SOFT_CLEAR 0.50f /* from the middle: nothing up to here, all of it at SOFT_FULL; 1 is the middle of each edge */
#define SOFT_FULL 1.15f
static void (*g_hud)(int);
static void soften(float amount)
{
    enum { WIDE = 12, HIGH = 8 };
    struct corner { float x, y, u, v; u32 color; } quad[4];
    struct { u32 pad0[4], texture; u32 pad1[2]; u32 repeat; u32 pad2[3]; float scale0[2]; u32 pad3[4]; float scale1[2]; u32 pad4[19]; short blend, pad5; int shader; } how;
    struct { float x, y, w, h, near, far, more[4]; } view;
    _Static_assert(__builtin_offsetof(__typeof__(how), texture) == 0x10 && __builtin_offsetof(__typeof__(how), repeat) == 0x1c && __builtin_offsetof(__typeof__(how), scale0) == 0x2c &&
        __builtin_offsetof(__typeof__(how), scale1) == 0x44 && __builtin_offsetof(__typeof__(how), blend) == 0x98 && __builtin_offsetof(__typeof__(how), shader) == 0x9c && sizeof how == 0xa0, "how");
    const char *const player_view = *(const char *const *)(g_base + 0x22d8e40);
    const int width = *(const int *)(g_base + 0x12e9250), height = *(const int *)(g_base + 0x12e9254);
    void *const device = *(void *const *)(g_base + 0x21e5d30);
    int *const targets = (int *)(g_base + 0x21e5d40);
    if (!player_view || !device || width < 64 || height < 64 || targets[0] != 1) return;
    const short *const window = (const short *)(player_view + 0x38); /* top, left, bottom, right */
    if (window[0] || window[1] || window[2] != height || window[3] != width) return; /* split screen */
    ((void (*)(int))(g_base + 0xd5d724))(0);
    const int blurred = ((int (*)(float, float))(g_base + 0xd600c8))(2.5f, 2.5f);
    /* back to the picture itself */
    char *const groups = g_base + 0x21fc040;
    void *const *(*const surface)(char *, int) = (void *const *(*)(char *, int))(g_base + 0xd13ba8);
    targets[0] = 1;
    ((void (*)(void *, int, void *))*(void **)(g_base + 0x12790c8))(device, 0, *surface(groups + 0x58, 1));
    const short *const last = (const short *)(g_base + 0x144cb60); /* its scissor, then its viewport */
    memset(&view, 0, sizeof view);
    view.x = *(const float *)(g_base + 0x21f1128) + (float)last[5]; view.y = *(const float *)(g_base + 0x21f112c) + (float)last[4];
    view.w = (float)(last[7] - last[5]); view.h = (float)(last[6] - last[4]); view.far = 1.0f;
    ((void (*)(void *, const void *))*(void **)(g_base + 0x1278e90))(device, &view);
    ((void (*)(const void *))(g_base + 0xd174bc))(last);
    void *const picture = surface(groups + 0x58 * (u64)blurred, blurred)[1];
    if (!picture) return;
    memset(&how, 0, sizeof how);
    how.texture = ((u32 (*)(void *))*(void **)(g_base + 0x1278410))(picture);
    how.scale0[0] = how.scale0[1] = how.scale1[0] = how.scale1[1] = 1.0f;
    how.blend = 3; how.shader = -1;
    u8 solid[HIGH + 1][WIDE + 1];
    for (int row = 0; row <= HIGH; row++) for (int column = 0; column <= WIDE; column++) {
        const float x = (float)(2 * column - WIDE) / (float)WIDE, y = (float)(2 * row - HIGH) / (float)HIGH;
        const float t = clamp((root(x * x + y * y) - SOFT_CLEAR) / (SOFT_FULL - SOFT_CLEAR), 0.0f, 1.0f);
        solid[row][column] = (u8)(255.0f * amount * t * t * (3.0f - 2.0f * t));
    }
    for (int row = 0; row < HIGH; row++) for (int column = 0; column < WIDE; column++) {
        static const u8 right[4] = { 0, 1, 1, 0 }, down[4] = { 0, 0, 1, 1 };
        int any = 0;
        for (int k = 0; k < 4; k++) {
            const int c = column + right[k], l = row + down[k];
            const float x = (float)(c * width / WIDE), y = (float)(l * height / HIGH);
            quad[k].x = x; quad[k].y = y; quad[k].u = (x + 0.5f) / (float)width; quad[k].v = (y + 0.5f) / (float)height;
            quad[k].color = (u32)solid[l][c] << 24 | 0xffffff;
            any |= solid[l][c];
        }
        if (any) ((void (*)(const void *, struct corner *))*(void **)(g_base + 0x1279380))(&how, quad);
    }
    ((void (*)(void *, int, void *, u64))*(void **)(g_base + 0x1278e28))(device, 0, 0, 0xffffffff80000000ull);
    *(int *)(g_base + 0x12f3ce0) = -1;
}
static void hud(int user)
{
    const float ease = user == 0 ? g_sight[0].ease : 0.0f;
    if (ease > 0.0f) soften(ease * ease * (3.0f - 2.0f * ease));
    g_hud(user);
}
static int extend_hud(void)
{
    void *volatile *const slot = (void *volatile *)(g_base + 0x127a3a0);
    if (*slot == (void *)hud) return 1;
    const u64 page = (u64)slot & ~0x3fffull;
    if (mprotect((void *)page, 0x4000, 3)) return 0;
    g_hud = (void (*)(int))*slot;
    *slot = (void *)hud;
    mprotect((void *)page, 0x4000, 1);
    return 1;
}

/* ---- Halo's own Game Controls page: our rows after Controller Rumble ---- */
enum { OURS = 15, ID_TITLE = 0x72100010, ID_HINT = 0x72100020, ID_VALUE = 0x72100100 };
static const int k_ours[OURS] = { VIBRATE, DEVICE, RUMBLE, LEFT, RIGHT, TAP, AIM, SPRINT, SIGHTS, GYRO_WHEN, GYRO_X, GYRO_Y, FLIP_GYRO, ZERO, RECOIL };
static int kind_of(int row) /* of value: a number, or one of these */
{
    return row == ZERO ? 0x800 : missing(row) ? 0x600 : row == VIBRATE ? 0x700 : row == FLIP_GYRO ? 0x500 : row == GYRO_WHEN ? 0x400 : row >= GYRO_X ? 0x300 : row == AIM ? 0x200 :
        row == TAP || row == SPRINT || row == SIGHTS || row == RECOIL ? 0x100 : 0;
}
static int ours(int name) { return name >= ID_TITLE && name < ID_TITLE + OURS; }
enum { TAB_LEFT = 2, TAB_RIGHT = 4 };
enum { NAME = 0x29c, DESCRIPTION = 0x29e, DISPLAY_NAME = 0x10010, DISPLAY_GROUP = 0x10012, VALUE = 0x10a, ITEMS = 0x1010a };
typedef int (*string_id_fn)(void *, int, int, int *);
typedef int (*element_fn)(void *);
#define METHOD(object, offset, type) (*(type *)(*(char **)(object) + (offset)))
static void *g_original[5];

/* Halo's own Controller Rumble row gives way to our Vibration, which the rest go by (patch.py leaves the game's switch out of it).
 * The rest of gyro aiming, and how hard what vibrates does, are only there while they matter. The game asks for every row anew as it draws, so rows can come and go. */
static int under(int row) /* the row that this one belongs to, or -1 */
{
    return row == GYRO_X || row == GYRO_Y || row == FLIP_GYRO || row == ZERO ? GYRO_WHEN : row == DEVICE || row == RUMBLE ? VIBRATE : -1;
}
static int hidden(int row)
{
    const int over = under(row);
    return over == GYRO_WHEN ? !g_value[GYRO_WHEN] : over == VIBRATE && !(g_value[VIBRATE] & (row == DEVICE ? BY_DEVICE : BY_CONTROLLER));
}
static int listed(int extra) /* which of ours this is, the first being 1; OURS: none */
{
    int i = 0;
    for (; i < OURS; i++) if (!hidden(k_ours[i]) && --extra == 0) break;
    return i;
}
static int shown(void) { int n = 0; for (int i = 0; i < OURS; i++) n += !hidden(k_ours[i]); return n; }
static int controls_count(void *data) { return ((element_fn)g_original[0])(data) - 1 + shown(); }
static int controls_string_id(void *data, int element, int column, int *out)
{
    const int extra = element - *(int *)((char *)data + 0x120) + 1; /* after the disc's own rows: ours, for the game's rumble, and the rest */
    const int have = shown();
    if (extra >= 1 && extra <= have) {
        const int which = listed(extra);
        const int group = *(int *)((char *)data + 0x124);
        if (column == NAME || column == DISPLAY_NAME) *out = ID_TITLE + which;
        else if (column == DESCRIPTION) *out = ID_HINT + which;
        else if (column == DISPLAY_GROUP && group != -1) *out = group;
        else return 0;
        return 1;
    }
    return ((string_id_fn)g_original[1])(data, extra > have ? element - have + 1 : element, column, out);
}
enum { ID_LAYOUT = 0x72120000, BUTTON_LAYOUT = 0x10122 }; /* CUSTOM 1 and CUSTOM 2, and then all else the Button Layout screen says; the row in Game Controls */
static int sidebar_string_id(void *data, int element, int column, int *out)
{
    if (element != -1 && column == VALUE) {
        void *base = *(void **)((char *)data + 0x10);
        int name = -1;
        if ((METHOD(base, 0x68, string_id_fn)(base, element, NAME, &name) & 1) && name == BUTTON_LAYOUT && g_bt.layout) { *out = ID_LAYOUT + g_bt.layout - 1; return 1; }
        if (ours(name)) {
            *out = ID_VALUE + (missing(k_ours[name - ID_TITLE]) ? 0 : g_value[k_ours[name - ID_TITLE]]) + kind_of(k_ours[name - ID_TITLE]);
            return 1;
        }
    }
    return ((string_id_fn)g_original[2])(data, element, column, out);
}
static int controls_text(void *screen, int id, unsigned short *out)
{
    char value[12] = { 0 };
    const char *text = 0;
    if (ours(id)) text = k_rows[k_ours[id - ID_TITLE]].label;
    else if (id == ID_LAYOUT || id == ID_LAYOUT + 1) text = id & 1 ? "CUSTOM 2" : "CUSTOM 1";
    else if (g_bt.layout && (id == 0x25b9 || id == 0x25ba || id == 0x25bd || id == 0x25be || id == 0x25bc || id == 0x25c0)) text = g_bt.layout == 2 ? "Custom 2. This is your own button layout." : "Custom 1. This is your own button layout.";
    else if (id >= ID_HINT && id < ID_HINT + OURS) text = k_rows[k_ours[id - ID_HINT]].about;
    else if (id >= ID_VALUE && id <= ID_VALUE + 50) { put_int(value, sizeof value, id - ID_VALUE); put(value, sizeof value, "%"); text = value; }
    else if (id == ID_VALUE + 0x100 || id == ID_VALUE + 0x101) text = id & 1 ? "ON" : "OFF";
    else if (id == ID_VALUE + 0x200 || id == ID_VALUE + 0x201) text = id & 1 ? "HALO CE" : "HALO 3";
    else if (id == ID_VALUE + 0x300) text = "OFF";
    else if (id > ID_VALUE + 0x300 && id <= ID_VALUE + 0x30c) { put_int(value, sizeof value, 25 * (id - ID_VALUE - 0x300)); put(value, sizeof value, "%"); text = value; }
    else if (id >= ID_VALUE + 0x400 && id <= ID_VALUE + 0x402) { static const char *const when[4] = { "OFF", "AIMING", "ALWAYS" }; text = when[id & 3]; }
    else if (id >= ID_VALUE + 0x500 && id <= ID_VALUE + 0x503) { static const char *const flips[4] = { "OFF", "VERTICAL", "HORIZONTAL", "BOTH" }; text = flips[id & 3]; }
    else if (id == ID_VALUE + 0x600) text = "NOT FOUND";
    else if (id >= ID_VALUE + 0x700 && id <= ID_VALUE + 0x703) { static const char *const by[4] = { "OFF", "DEVICE", "CONTROLLER", "BOTH" }; text = by[id & 3]; }
    else if (id == ID_VALUE + 0x800) text = "PRESS A";
    if (!text) return ((int (*)(void *, int, unsigned short *))g_original[3])(screen, id, out);
    int i = 0;
    if (ours(id) && under(k_ours[id - ID_TITLE]) != -1) for (; i < 4; i++) out[i] = ' '; /* set in, below the row it belongs to */
    for (; *text && i < 1023; i++) out[i] = (u8)*text++;
    out[i] = 0;
    return 1;
}
static volatile int g_zero; /* it was chosen: Zero.java does the rest */
__attribute__((visibility("default"))) u8 Java_io_github_summers_1aaron_halo3_Tuning_zero(void **env, void *cls) { return __atomic_exchange_n(&g_zero, 0, __ATOMIC_ACQ_REL) != 0; }
static int controls_chosen(void *screen, const void *message, int list, void *item, void *data)
{
    int name = -1;
    if (list == ITEMS && data && (METHOD(data, 0x68, string_id_fn)(data, METHOD(item, 0x28, element_fn)(item), NAME, &name) & 1) &&
        ours(name)) {
        if (k_ours[name - ID_TITLE] == ZERO) g_zero = 1; else step_row(k_ours[name - ID_TITLE], 1, 1);
        return 1;
    }
    return ((int (*)(void *, const void *, int, void *, void *))g_original[4])(screen, message, list, item, data);
}
__attribute__((visibility("hidden"))) int tab_pressed(int name, int valid, int event)
{
    if (!(valid & 1) || !ours(name)) return 0;
    if (k_ours[name - ID_TITLE] == ZERO) return 1;
    step_row(k_ours[name - ID_TITLE], event == TAB_RIGHT ? 1 : -1, kind_of(k_ours[name - ID_TITLE]) && kind_of(k_ours[name - ID_TITLE]) != 0x300);
    return 1;
}
/* ---- more rows on a page, and Exit Game in the main menu ----
 * A list has as many slots as its tag; the rest scrolls. The game adds one to its Settings list for Reset PC Defaults; this
 * is that routine, for any list and number. */
enum { ITEM = 5, LIST = 7, ROWS = 10, MENU_ROWS = 7, MAIN_MENU = 0x10080, CONTROLS_SCREEN = 0x10092, LEAVE_GAME = 0x106 };
typedef char *(*create_fn)(void *, const void *);
typedef void (*start_fn)(void *, const void *);
typedef const char *(*look_fn)(void *);
static void add_slots(char *list, int want)
{
    char *(*const sibling)(void *) = (char *(*)(void *))(g_base + 0x9c7b10); /* the widget a link leads to */
    if (!list) return;
    const int count = *(const int *)(list + 0x138), skin = *(const int *)(list + 0x130);
    const u32 rows = *(const u32 *)(list + 0x13c);
    int have = 0;
    for (char *w = sibling(list + 0x28); w; w = sibling(w + 0x40)) have += *(const int *)(w + 8) == ITEM;
    if (count < 2 || have != count || !rows || skin == -1) return;
    char *screen = ((char *(*)(void *))(g_base + 0x9c8e74))(list);
    const char *look = tag_get((u32)skin & 0xffff), *last = tag_memory(rows) + 0x30 * (count - 1);
    if (!screen || !look) return;
    for (int i = count; i < want; i++) {
        short row[0x18];
        for (int k = 0; k < 0x18; k++) row[k] = ((const short *)last)[k];
        for (int k = 6; k < 14; k += 4) { /* its place for wide and for square screens: top, left, bottom, right */
            const short pitch = (short)((row[k] - ((const short *)(last - 0x30))[k]) * (i - count + 1));
            row[k] += pitch;
            if (row[k + 2]) row[k + 2] += pitch;
        }
        char *item = METHOD(screen, 0xa8, create_fn)(screen, row);
        if (!item) return;
        ((void (*)(void *, void *))(g_base + 0x9caae8))(list, item);
        *(int *)(item + 0x130) = i;
        METHOD(item, 0x108, start_fn)(item, row);
        const char *core = METHOD(item, 0x48, look_fn)(item);
        ((void (*)(void *, const void *, int, int))(g_base + 0x9ca204))(item, look, *(const int *)(item + 0x128), *(const short *)(core + 0xc));
    }
}
static char *list_of(void *screen, int name) { return ((char *(*)(void *, int, int))(g_base + 0x9cf3a8))(screen, LIST, name); }
/* The help under the list starts where row 8 goes, so on this screen it moves down by the rows added. */
static int make_room(void) /* 0: it could not be moved, so there is no room for more rows */
{
    const int index = ((int (*)(int))(g_base + 0xac24bc))(CONTROLS_SCREEN);
    const char *screen = index == -1 ? 0 : tag_get((u32)index & 0xffff);
    if (!screen) return 0;
    int moved = 0;
    const int groups = *(const int *)(screen + 0x5c);
    const u32 at = *(const u32 *)(screen + 0x60);
    for (int i = 0; at && groups < 32 && i < groups; i++) {
        const char *group = tag_memory(at) + 0x6c * i;
        const u32 text = *(const u32 *)(group + 0x4c);
        if (*(const int *)(group + 0x48) != 1 || !text) continue;
        char *t = (char *)tag_memory(text);
        const int model = *(const int *)(t + 0xc);
        const char *base = model == -1 ? 0 : tag_get((u32)model & 0xffff);
        const short *from = base ? (const short *)(base + 0xc) : 0;
        short *place = (short *)(t + 0x1c);
        if (!from || from[0] != 262 || from[1] != 44) continue; /* not it */
        if (place[0] == from[0] + 25 * (ROWS - 7)) { moved = 1; continue; } /* done on an earlier visit */
        if (place[0] || place[1] || place[2] || place[3]) continue;
        /* the game keeps its map data read-only */
        if (mprotect((void *)((u64)place & ~0x3fffull), 0x4000, 3) || mprotect((void *)((u64)(place + 3) & ~0x3fffull), 0x4000, 3)) return 0;
        moved = 1;
        place[0] = from[0] + 25 * (ROWS - 7); place[1] = from[1]; place[2] = from[2]; place[3] = from[3];
    }
    return moved;
}
static void *g_menus[6];
static int g_room; /* the rows a settings page can show */
static void page_load(void *screen) { g_room = make_room() ? ROWS : 7; ((void (*)(void *))g_menus[0])(screen); }
static void page_setup(void *screen) { add_slots(list_of(screen, ITEMS), g_room); ((void (*)(void *))g_menus[1])(screen); }
static void controls_load(void *screen) { g_room = make_room() ? ROWS : 7; ((void (*)(void *))g_menus[2])(screen); }
static void controls_setup(void *screen) { add_slots(list_of(screen, ITEMS), g_room); ((void (*)(void *))g_menus[3])(screen); }
/* The main menu has a last entry for leaving, which the released game switches off; patch.py leaves it on. Choosing it fades
 * the menu out and notes the time; the Java side waits for that and closes the app. */
static void main_setup(void *screen) { add_slots(list_of(screen, MAIN_MENU), MENU_ROWS); ((void (*)(void *))g_menus[4])(screen); }
static int main_text(void *screen, int id, unsigned short *out)
{
    if (id != LEAVE_GAME) return ((int (*)(void *, int, unsigned short *))g_menus[5])(screen, id, out);
    const char *text = "EXIT GAME";
    for (int i = 0; ; i++) { out[i] = (u8)text[i]; if (!text[i]) return 1; }
}
/* ---- the player's name ----
 * It is the name of a profile, and the port's own Guide is where profiles are. What the Guide lacks is added to it here: Change Name,
 * on the page where a player chooses a profile, and starting with the profile used last instead of with Player 1. The new name goes
 * into the port's own list of profiles, so that the Guide, the game and the other players all have it from there. A profile's saves
 * and settings go by its number, which stays. The list is made anew at every start: ours has the names, by number, in a file. */
enum { ID_TIP = 0x72110000, ID_TIP_HINT, ID_GUIDE = 0x72110004, NAME_ROOM = 16, PENDING = 997, PROFILES = 0x468e438, PROFILES_MOST = 64, PLAYERS = 4,
       GUIDE = 0x1357a90, GUIDE_SIGNIN = 2, GUIDE_RESUME = 1, GUIDE_MOST = 96, GUIDE_ITEM = 0x128, RENAME = 0x52454e41 };
typedef struct { char name[NAME_ROOM]; u64 number; } profile_t;
typedef struct { int kind, pad; u64 profile, sponsor, guest, serial; } player_t;
static struct { int count, asked; u64 last; profile_t of[PROFILES_MOST]; } g_names;
static int (*g_signed_in)(u32 user, u32 flags, char *info);
static unsigned short g_typed[NAME_ROOM];
static struct { volatile u64 result; u64 more[7]; } g_typing; /* an XOVERLAPPED */
static struct { volatile int wanted, open; int player, pane, back, taken; } g_rename; /* players and panes from 1 */
static profile_t *profiles(void) { return (profile_t *)(g_base + PROFILES + 0x10); }
static u64 profile_count(void) { const u64 n = *(const volatile u64 *)(g_base + PROFILES + 0x610); return n < PROFILES_MOST ? n : PROFILES_MOST; }
static player_t *players(void) { return (player_t *)(g_base + PROFILES + 0xbd8); }
static void profiles_lock(void) { while (__atomic_test_and_set(g_base + PROFILES + 8, __ATOMIC_ACQUIRE)) __asm__ volatile("yield"); }
static void profiles_unlock(void) { __atomic_clear(g_base + PROFILES + 8, __ATOMIC_RELEASE); }
static profile_t *profile_of(int player) /* 0: nobody there, or a guest */
{
    const player_t *const p = &players()[player];
    return *(const volatile u64 *)(g_base + PROFILES) == 2 && p->kind == 1 && p->profile < profile_count() ? &profiles()[p->profile] : 0;
}
static int same_name(const char *a, const char *b) { int i = 0; while (i < NAME_ROOM - 1 && a[i] && lower(a[i]) == lower(b[i])) i++; return lower(a[i]) == lower(b[i]); }
static int name_put(char *out, const unsigned short *in) /* letters, digits and single spaces; its length */
{
    int n = 0;
    for (int i = 0; i < NAME_ROOM - 1 && in[i]; i++) {
        const unsigned short c = in[i];
        if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c == ' ' && n && out[n - 1] != ' ')) out[n++] = (char)c;
    }
    while (n && out[n - 1] == ' ') n--;
    for (int i = n; i < NAME_ROOM; i++) out[i] = 0;
    return n;
}
static void name_file(char *out, u64 cap, const char *more) { out[0] = 0; put(out, cap, g_file); put(out, cap, ".names"); put(out, cap, more); }
static void name_keep(u64 number, const char *name)
{
    int i = 0;
    while (i < g_names.count && g_names.of[i].number != number) i++;
    if (i == PROFILES_MOST) return;
    if (i == g_names.count) g_names.count++;
    g_names.of[i].number = number;
    for (int k = 0; k < NAME_ROOM; k++) g_names.of[i].name[k] = name[k];
}
/* a line for each: its number in 16 digits, a space, the name; "last" with the number of the profile used last; "asked" */
static void names_load(void)
{
    static char text[4096];
    char file[540];
    name_file(file, sizeof file, "");
    const int fd = open(file, 0);
    if (fd < 0) return;
    const long n = pread(fd, text, sizeof text - 1, 0);
    close(fd);
    for (long at = 0; at < n; at++) {
        const long line = at;
        while (at < n && text[at] != '\n') at++;
        const long size = at - line;
        const char *const l = text + line;
        if (size == 5 && l[0] == 'a') { g_names.asked = 1; continue; }
        const int last = size == 21 && l[0] == 'l';
        if (!last && size < 18) continue;
        u64 number = 0;
        int ok = 1;
        for (int i = 0; i < 16; i++) { const int c = l[(last ? 5 : 0) + i], d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; if (d < 0) ok = 0; else number = number << 4 | (u64)d; }
        if (!ok) continue;
        if (last) { g_names.last = number; continue; }
        unsigned short wide[NAME_ROOM] = { 0 };
        char name[NAME_ROOM];
        for (long i = 0; i < size - 17 && i < NAME_ROOM - 1; i++) wide[i] = (u8)l[17 + i];
        if (name_put(name, wide)) name_keep(number, name);
    }
}
static void names_save(void)
{
    static char text[4096];
    char file[540], fresh[540];
    long n = 0;
    for (int i = -1; i < g_names.count; i++) {
        const u64 number = i < 0 ? g_names.last : g_names.of[i].number;
        if (!number) continue;
        if (i < 0) for (const char *w = "last "; *w; w++) text[n++] = *w;
        for (int k = 60; k >= 0; k -= 4) text[n++] = "0123456789abcdef"[number >> k & 15];
        if (i >= 0) { text[n++] = ' '; for (const char *w = g_names.of[i].name; *w; w++) text[n++] = *w; }
        text[n++] = '\n';
    }
    if (g_names.asked) for (const char *w = "asked\n"; *w; w++) text[n++] = *w;
    name_file(file, sizeof file, ""); name_file(fresh, sizeof fresh, ".new");
    const int fd = open(fresh, 01 | 0100 | 01000, 0600); /* O_WRONLY | O_CREAT | O_TRUNC */
    if (fd < 0) return;
    const int ok = write(fd, text, (u64)n) == n;
    if (close(fd) == 0 && ok) rename(fresh, file);
}
/* In place of the port's last step in making its list, before anyone has seen it. */
static void profiles_made(void)
{
    profile_t *const all = profiles();
    for (int i = 0; i < g_names.count; i++) for (u64 k = 0; k < profile_count(); k++) if (all[k].number == g_names.of[i].number) for (int c = 0; c < NAME_ROOM; c++) all[k].name[c] = g_names.of[i].name[c];
    /* the port leaves out a made profile with the name of one of its own four, which may have another by now */
    const profile_t *const made = (const profile_t *)(g_base + PROFILES + 0x620);
    u64 count = profile_count();
    for (u64 i = 0; i < *(const u64 *)(g_base + PROFILES + 0xbc0) && i < 60 && count < PROFILES_MOST; i++) {
        u64 k = 0;
        while (k < count && all[k].number != made[i].number && !same_name(all[k].name, made[i].name)) k++;
        if (k == count) { all[count++] = made[i]; *(volatile u64 *)(g_base + PROFILES + 0x610) = count; }
    }
    player_t *const p = players();
    for (u64 k = 0; g_names.last && p->kind == 1 && k < count; k++) {
        if (all[k].number != g_names.last) continue;
        int free = 1;
        for (int i = 1; i < PLAYERS; i++) if (p[i].kind == 1 && p[i].profile == k) free = 0;
        if (free) p->profile = k;
        break;
    }
}
/* The port's online service keeps a profile's account in a file named after the profile: it goes along. */
static void account_moves(const char *from, const char *to)
{
    static const char *const old = "http://slopboxlive.com"; /* the port still reads what it made for this one */
    void (*const path)(const char *, const char *, char *) = (void *)(g_base + 0x115dad8);
    for (int i = 0; i < 2; i++) {
        char a[1024], b[1024], aside[1040];
        const char *const server = i ? old : g_base + 0x45c5c98;
        if (!server[0]) continue;
        path(from, server, a); path(to, server, b);
        if (!a[0] || !b[0] || same_name(from, to)) continue;
        const int is = open(a, 0);
        if (is < 0) continue;
        close(is);
        aside[0] = 0; put(aside, sizeof aside, b); put(aside, sizeof aside, ".old");
        rename(b, aside); /* there is none, but for one left by a profile of long ago */
        rename(a, b);
    }
}
static int on_live(int player) { return ((int (*)(u64))(g_base + 0x118d108))((u64)player); }
static int name_change(int player, const char *name) /* 0: another profile has that one */
{
    char was[NAME_ROOM] = { 0 };
    int ok = 0;
    profiles_lock();
    profile_t *const mine = profile_of(player);
    if (mine) {
        ok = 1;
        for (u64 k = 0; k < profile_count(); k++) if (&profiles()[k] != mine && same_name(profiles()[k].name, name)) ok = 0;
        if (ok) { for (int i = 0; i < NAME_ROOM; i++) { was[i] = mine->name[i]; mine->name[i] = name[i]; } name_keep(mine->number, name); }
    }
    profiles_unlock();
    if (!mine) return 1;
    if (ok) { account_moves(was, name); names_save(); }
    return ok;
}
static int guide_showing(void) { return *(const volatile int *)(g_base + GUIDE + 0xc) != 0; }
static void open_guide(int controller);
/* The port's own keyboard on the screen, which the Guide has too. */
static void name_ask(void)
{
    static const unsigned short change[] = u"Change Name", first[] = u"Your Name",
        rule[] = u"Up to 15 letters, numbers and spaces. Your saves and progress stay as they are.",
        call[] = u"What should other players call you? You can change it later in the Guide (Y in the main menu).",
        taken[] = u"Another profile on this device has that name. Up to 15 letters, numbers and spaces.";
    const profile_t *const mine = profile_of(g_rename.player - 1);
    if (!mine) { g_rename.wanted = 0; return; }
    unsigned short now[NAME_ROOM];
    int usual = 1;
    for (int i = 0; i < NAME_ROOM; i++) { now[i] = (u8)mine->name[i]; g_typed[i] = 0; if (i < 7 && mine->name[i] != "Player "[i]) usual = 0; }
    for (int i = 0; i < 7; i++) g_typing.more[i] = 0;
    g_typing.result = PENDING;
    int (*const keyboard)(u32, u32, const void *, const void *, const void *, void *, u32, void *) = *(void **)(g_base + 0x127ad90);
    /* with "Player 1" the first letter typed replaces it all */
    if (keyboard((u32)(g_rename.pane - 1), usual ? 0x10000000 : 0, now, g_rename.back ? change : first, g_rename.taken ? taken : g_rename.back ? rule : call, g_typed, NAME_ROOM, &g_typing) != PENDING) return; /* again with the next frame */
    g_rename.wanted = 0; g_rename.open = 1;
    if (!g_rename.back && !g_names.asked) { g_names.asked = 1; names_save(); }
}
static void name_typed(void)
{
    if (__atomic_load_n(&g_typing.result, __ATOMIC_ACQUIRE) == PENDING) return;
    g_rename.open = 0;
    char name[NAME_ROOM];
    if (!g_typing.result && name_put(name, g_typed) && !name_change(g_rename.player - 1, name)) { g_rename.taken = 1; g_rename.wanted = 1; return; }
    if (g_rename.back) open_guide(g_rename.pane - 1); /* to where it was asked for; B: as it was */
}
/* Whether others can be in the lobby: its session is there, and for the network or the online service. */
static int with_others(void)
{
    const char *const map = g_base + 0x142ab04, *const menu = "mainmenu", *const net = g_base + 0x12be7a0;
    for (int i = 0; i < 9; i++) if (map[i] != menu[i]) return 0;
    const char *const session = *(const char *const *)(net + 0xa8);
    if (net[0] != 1 || !session) return 0;
    const int state = *(const int *)(session + 0x68718);
    return state >= 4 && state < 10 && *(const int *)(session + 0x28) > 0;
}
/* With every frame, on the game's thread. */
static void names_tick(void)
{
    static int lobby;
    if (g_rename.open) name_typed();
    if (g_rename.wanted) { if (!guide_showing()) name_ask(); return; }
    if (g_rename.open) return;
    const profile_t *const mine = profile_of(0);
    if (!mine) { lobby = 0; return; }
    if (mine->number != g_names.last) { g_names.last = mine->number; names_save(); }
    /* once: whoever is still Player 1 in a lobby that others can be in. A second for the lobby to be there. */
    lobby = !g_names.asked && !guide_showing() && same_name(mine->name, "Player 1") && with_others() ? lobby + 1 : 0;
    if (lobby < 60 || on_live(0)) return;
    lobby = 0;
    g_rename.player = g_rename.pane = 1; g_rename.back = g_rename.taken = 0; g_rename.wanted = 1;
}
/* The Guide's page where a player chooses a profile: Change Name goes before the last item, Sign Out. To the Guide it is one more
 * Resume Game: choosing it closes the Guide, and then the keyboard comes. */
static int guide_items(int pane, const int *level, char *items)
{
    int n = ((int (*)(int, const int *, char *))(g_base + 0x118d64c))(pane, level, items);
    if (level[0] != GUIDE_SIGNIN || *(const int *)(g_base + GUIDE + 0x68) == 1 || n < 1 || n >= GUIDE_MOST || pane < 0 || pane >= PLAYERS) return n;
    const int slot = *(const int *)(g_base + GUIDE + 0x6e0 + 0x5a8 * pane + 0x3b0), player = slot >= 0 && slot < PLAYERS ? slot : pane;
    const profile_t *const mine = profile_of(player);
    if (!mine) return n;
    char *const item = items + GUIDE_ITEM * (n - 1);
    for (int i = 0; i < GUIDE_ITEM; i++) { item[GUIDE_ITEM + i] = item[i]; item[i] = 0; }
    *(int *)item = GUIDE_RESUME; *(u64 *)(item + 8) = RENAME + (u64)player;
    put(item + 0x14, 64, "Change Name"); put(item + 0x54, 64, mine->name);
    *(int *)(item + 0x94) = !on_live(player);
    *(const char **)(item + 0xa0) = "Online you have the name of your SlopBox Live account.";
    put(item + 0xa8, 128, "Your saves and progress stay as they are.");
    return n + 1;
}
static int guide_chosen(int pane, const int *level, char *items)
{
    const int n = guide_items(pane, level, items), at = level[2];
    if (at < 0 || at >= n) return n;
    const char *const item = items + GUIDE_ITEM * at;
    const u64 player = *(const u64 *)(item + 8) - RENAME;
    if (*(const int *)item == GUIDE_RESUME && player < PLAYERS && *(const int *)(item + 0x94)) {
        g_rename.player = (int)player + 1; g_rename.pane = pane + 1; g_rename.back = 1; g_rename.taken = 0; g_rename.wanted = 1;
    }
    return n;
}
/* ---- the notification shade ----
 * The port stops the whole game while another window is on top of it: the notification shade, a volume panel, a question of ours.
 * With others in the game they all wait for this player, and are thrown out after ten seconds. So it goes on now, but for a game
 * that is played on this device alone, which that pauses. Whatever is held down is let go of either way. Leaving the game for
 * another app still stops it: there is no screen to draw to then. */
static const char *volatile g_game; /* the game's own account of the one being played; only its thread can look it up */
static void game_found(void)
{
    if (!g_game) g_game = *((const char **(*)(void *))(g_base + 0x122f41c))(g_base + 0x128d2b0);
}
static int played_alone(void)
{
    const char *const map = g_base + 0x142ab04, *const menu = "mainmenu"; /* there others may be in the lobby */
    int i = 0;
    while (i < 9 && map[i] == menu[i]) i++;
    return i < 9 && map[0] && g_game && g_game[0x14] == 1; /* 1: local, 2 to 5: with other devices */
}
static void window_focus(int focused)
{
    if (focused || played_alone()) { ((void (*)(int))(g_base + 0x117ded0))(focused); return; }
    void *const input = g_base + 0x46226d8;
    ((int (*)(void *))(g_base + 0x1234d50))(input);
    ((void (*)(void))(g_base + 0x1118124))();
    ((int (*)(void *))(g_base + 0x1234da0))(input);
    ((void (*)(void))(g_base + 0x116ac8c))();
}
/* ---- a solo game is for one ----
 * The port starts everybody who is signed in from "Resume Solo Game", in split screen, and nobody from "Start Solo Game" but one alone.
 * Here both are for whoever chooses them: to the game the other controllers are signed out for as long as that game goes on. Their
 * profiles stay where they are in the Guide. It is chosen once the game has let the others go, a few frames later. */
enum { NOT_THERE = (int)0x80070525, CONTROLLERS = 0x14a14e0, CONTROLLER = 0x9f0, START_SOLO = 0x100f5, RESUME_SOLO = 0x100f6 };
enum { NOBODY, WAITING, STARTING, PLAYING };
static u32 (*g_sign_state)(u32 user);
static struct { volatile int phase, pad, choice; volatile double since; long message[8]; } g_alone;
static volatile int g_only = -1; /* while a player's own saved game is looked for */
static int held_back(u32 user) { return user < 4 && (g_only >= 0 ? (int)user != g_only : g_alone.phase != NOBODY && (int)user != g_alone.pad); }
static char *controller_of(int pad) { return g_base + CONTROLLERS + CONTROLLER * (u64)(u32)pad; }
static int is_playing(int pad) { char *const c = controller_of(pad); return ((int (*)(void *))(g_base + 0x9b9674))(c) & 1 || *(const unsigned short *)c & 4; }
static int in_menus(void) { return g_game && *(const int *)(g_game + 0x10) == 3; }
static int has_squad(void)
{
    const char *const net = g_base + 0x12be7a0, *const squad = *(const char *const *)(net + 0xa8);
    return *net == 1 && squad && (u32)(*(const int *)(squad + 0x68718) - 4) < 7;
}
/* Everybody is back as soon as the game is over: a second after the menus are there again. */
static void alone_tick(void)
{
    if (g_alone.phase == WAITING && now() - g_alone.since > 6.0) g_alone.phase = NOBODY; /* the menu is gone */
    if (g_alone.phase != STARTING && g_alone.phase != PLAYING) return;
    if (!in_menus()) { if (g_game && *(const int *)(g_game + 0x10) == 1) g_alone.phase = PLAYING; g_alone.since = now(); }
    else if (g_alone.phase == PLAYING && now() - g_alone.since > 1.0) g_alone.phase = NOBODY;
}
/* Whose saved game there is to go on with, each looked at as if alone. */
static int solo_save(int pad, void *options)
{
    int (*const look)(int, void *) = (int (*)(int, void *))(g_base + 0xa38178);
    int found = -1;
    for (int i = 0; i < 4 && found < 0; i++) {
        if ((pad >= 0 && i != pad) || held_back((u32)i) || !is_playing(i)) continue;
        g_only = i;
        if (look(i, options) == i) found = i;
        g_only = -1;
    }
    return found;
}
typedef int (*chosen_fn)(void *screen, const char *message, int list, void *item, void *data);
static chosen_fn g_menu_chosen;
static int fake_element(void *item) { return 0; }
static int fake_value(void *data, int element, int column, int *out) { *out = g_alone.choice; return 1; }
static int menu_chosen(void *screen, const char *message, int list, void *item, void *data)
{
    int value = -1;
    const int pad = *(const int *)(message + 0x14);
    if (list != 0x10080 || *(const volatile u8 *)(g_base + 0x14c0c74) || *(const volatile float *)(g_base + 0x14c0c70) > 0.0001f || (u32)pad > 3) return g_menu_chosen(screen, message, list, item, data);
    if (g_alone.phase == WAITING) return 1;
    const int element = (*(int (**)(void *))(*(char **)item + 0x28))(item);
    if (!((*(int (**)(void *, int, int, int *))(*(char **)data + 0x68))(data, element, 0x29c, &value) & 1)) value = -1;
    if (value != START_SOLO && value != RESUME_SOLO) { g_alone.phase = NOBODY; return g_menu_chosen(screen, message, list, item, data); }
    int others = g_alone.phase != NOBODY && pad != g_alone.pad;
    for (int i = 0; i < 4; i++) others |= i != pad && is_playing(i);
    if (!others) return g_menu_chosen(screen, message, list, item, data);
    if (g_alone.phase == NOBODY && !is_playing(pad)) return 1; /* not signed in itself */
    for (int i = 0; i < 8; i++) g_alone.message[i] = ((const long *)message)[i];
    g_alone.choice = value; g_alone.since = now(); g_alone.pad = pad; g_alone.phase = WAITING;
    return 1;
}
/* With every frame of the main menu while it is there; `top`: nothing is over it. */
static void alone_menu(char *screen, int top)
{
    if (g_alone.phase != WAITING && g_alone.phase != STARTING) return;
    const double time = now();
    if (g_alone.phase == STARTING) { /* back from the choice of difficulty, or it came to nothing */
        const int still = !top || has_squad() || *(const volatile u8 *)(g_base + 0x14bd520) || *(const volatile u8 *)(g_base + 0x14c0c74) || *(const volatile float *)(g_base + 0x14c0c70) > 0.0001f;
        if (still) g_alone.since = time;
        else if (time - g_alone.since > 1.0) g_alone.phase = NOBODY;
        return;
    }
    int gone = is_playing(g_alone.pad);
    for (int i = 0; i < 4; i++) {
        if (i == g_alone.pad) continue;
        char *const c = controller_of(i);
        int *const leaving = (int *)(c + 0x9e8); /* since when; the game waits a second in case it was a mistake */
        const u32 user = *(const unsigned short *)(c + 2);
        *(unsigned short *)c &= (unsigned short)~4u;
        if (user < 4 && *(const int *)(*(char *const *)(g_base + 0x1278e88) + 0x188 * (u64)user + 0xb0) == 1) {
            gone = 0;
            if (*leaving && ((int (*)(void))*(void **)(g_base + 0x1278558))() - *leaving < 1000) *leaving -= 1001;
        }
    }
    if (time - g_alone.since > 5.0) { g_alone.phase = NOBODY; return; }
    if (!gone || screen[0x1bbe]) return; /* or it is still looking through its files */
    static void *kinds[14]; /* a method table each for the two that the menu asks what was chosen */
    void *item = kinds, *data = kinds;
    kinds[0x28 / 8] = (void *)fake_element; kinds[0x68 / 8] = (void *)fake_value;
    if (g_alone.choice == RESUME_SOLO && solo_save(g_alone.pad, 0) < 0) g_alone.choice = START_SOLO; /* the saved game was another's */
    g_alone.since = time; g_alone.phase = STARTING;
    g_menu_chosen(screen, (const char *)g_alone.message, 0x10080, &item, &data);
}
static int signed_in(u32 user, u32 flags, char *info) /* the game asks for each of the four with every frame */
{
    if (user == 0) { game_found(); names_tick(); alone_tick(); }
    const int is = g_signed_in(user, flags, info);
    return is >= 0 && held_back(user) ? NOT_THERE : is;
}
static u32 sign_state(u32 user) { return held_back(user) ? 0 : g_sign_state(user); }
static int stand_in(u64 at, u64 usual, void *ours, void **was);
static int extend_name(void)
{
    names_load();
    if (*(const volatile u64 *)(g_base + PROFILES) == 2) { profiles_lock(); profiles_made(); profiles_unlock(); } /* made already */
    const int solo = stand_in(0x1278b68, 0x11a189c, (void *)sign_state, (void **)&g_sign_state) && stand_in(0x1251480, 0xa398a0, (void *)menu_chosen, (void **)&g_menu_chosen);
    if (!solo) __android_log_write(5, "Halo3Tuning", "Solo games are for everybody");
    return stand_in(0x1278b70, 0x11a1af8, (void *)signed_in, (void **)&g_signed_in);
}
/* ---- a last row in Settings itself: Buy Me a Coffee ----
 * The port lists its pages there after the disc's own, then Reset PC Defaults. This one goes after that, and takes from it the panel
 * its text is in. Choosing it only sets a flag; Tuning.java asks before it opens the page. */
static void *g_tip_menus[5];
static volatile int g_tip;
static int tip_count(void *data) { return ((element_fn)g_tip_menus[0])(data) + 1; }
static int tip_string_id(void *data, int element, int column, int *out)
{
    const int last = ((element_fn)g_tip_menus[0])(data);
    if (element < last) return ((string_id_fn)g_tip_menus[1])(data, element, column, out);
    if (element > last) return 0;
    if (column == NAME || column == DISPLAY_NAME) *out = ID_TIP;
    else if (column == DESCRIPTION) *out = ID_TIP_HINT;
    else return column == DISPLAY_GROUP ? ((string_id_fn)g_tip_menus[1])(data, last - 1, column, out) : 0;
    return 1;
}
static void settings_setup(void *screen) { add_slots(list_of(screen, ITEMS), ROWS); ((void (*)(void *))g_tip_menus[2])(screen); }
static int settings_text(void *screen, int id, unsigned short *out)
{
    if (id != ID_TIP && id != ID_TIP_HINT) return ((int (*)(void *, int, unsigned short *))g_tip_menus[3])(screen, id, out);
    const char *text = id == ID_TIP ? "Buy Me a Coffee" : "Like my work? Buy me a coffee! Got an idea to make it better? I'm open to suggestions.";
    for (int i = 0; ; i++) { out[i] = (u8)text[i]; if (!text[i]) return 1; }
}
static int settings_chosen(void *screen, const void *message, int list, void *item, void *data)
{
    int name = -1;
    if (data && (METHOD(data, 0x68, string_id_fn)(data, METHOD(item, 0x28, element_fn)(item), NAME, &name) & 1) && name == ID_TIP) { g_tip = 1; return 1; }
    return ((int (*)(void *, const void *, int, void *, void *))g_tip_menus[4])(screen, message, list, item, data);
}
static int extend_settings(void)
{
    static const struct { u32 slot, original; } k[5] = { { 0x124fe78, 0xa86ed8 }, { 0x124fe08, 0xa86cd0 }, { 0x1252918, 0xa8523c }, { 0x12528f8, 0xa857ec }, { 0x1252950, 0xa85fa8 } };
    void *const mine[5] = { tip_count, tip_string_id, settings_setup, settings_text, settings_chosen };
    for (int i = 0; i < 5; i++) if (*(char **)(g_base + k[i].slot) != g_base + k[i].original && *(void **)(g_base + k[i].slot) != mine[i]) return 0;
    if (mprotect(g_base + 0x124c000, 0x8000, 3)) return 0;
    for (int i = 0; i < 5; i++) { g_tip_menus[i] = g_base + k[i].original; *(void *volatile *)(g_base + k[i].slot) = mine[i]; }
    mprotect(g_base + 0x124c000, 0x8000, 1);
    return 1;
}
__attribute__((visibility("default"))) u8 Java_io_github_summers_1aaron_halo3_Tuning_tip(void **env, void *cls) { return __atomic_exchange_n(&g_tip, 0, __ATOMIC_ACQ_REL) != 0; }
typedef int (*message_fn)(void *screen, const char *message);
static int stand_in(u64 at, u64 usual, void *ours, void **was);
/* ---- LB and RB go from tab to tab, Y opens the Guide, and in Settings X shows what is new ----
 * The Start menu's tabs, in the main menu and in every kind of game, get their input through one function. The game goes to the tab
 * beside it when left or right is pressed: a press of LB or RB becomes that, only where it would do so. */
enum { SETTINGS_TAB = 0x1252800, LB_BUTTON = 5, RB_BUTTON = 4, Y_BUTTON = 3, X_BUTTON = 2, MENU_SCREEN = 0x1251330 };
static message_fn g_tab_input;
static int (*g_key_text)(void *, int, unsigned short *);
static volatile int g_news;
static char *screen_of(void *widget) { return ((char *(*)(void *))(g_base + 0x9c8e74))(widget); }
/* What the Xbox button does, which hardly any Android device has: the port's own Guide (profiles, friends, lobby codes, the online service). */
static void open_guide(int controller) { ((void (*)(u64))(g_base + 0x1184834))(controller >= 0 && controller < 4 ? (u64)controller : 0); }
static int is_main_menu(const char *screen) { return screen && *(const char *const *)screen == g_base + MENU_SCREEN; }
static const u32 k_tabs[6] = { 0x124f420, 0x12514c0, 0x1251660, 0x1251800, 0x12519a0, SETTINGS_TAB };
static int is_tab(const char *screen) { for (int i = 0; screen && i < 6; i++) if (*(const char *const *)screen == g_base + k_tabs[i]) return 1; return 0; }
static int is_settings(const char *screen) { return screen && *(const char *const *)screen == g_base + SETTINGS_TAB; }
/* the lobbies: matchmaking, campaign, custom games, Forge, Theater */
static const struct { u32 table, input; } k_lobbies[5] = { { 0x12549c0, 0xa55c1c }, { 0x1254ba0, 0xa54b04 }, { 0x1254d80, 0xa55860 }, { 0x1254f60, 0xa53268 }, { 0x1255140, 0xa5090c } };
static int lobby(const char *screen) { for (int i = 0; screen && i < 5; i++) if (*(const char *const *)screen == g_base + k_lobbies[i].table) return i; return -1; }
/* Y there was friends, only for a player signed in online; they are in the Guide too */
static int lobby_input(void *screen, const char *message)
{
    const int which = lobby(screen);
    if (which < 0) return 0;
    if (*(const int *)(message + 0x20) == 13 && *(const int *)(message + 0x24) == Y_BUTTON && !*(const volatile u8 *)(g_base + 0x14c0c74)) { open_guide(*(const int *)(message + 0x14)); return 1; }
    return ((message_fn)(g_base + k_lobbies[which].input))(screen, message);
}
static int tab_input(void *screen, const char *message)
{
    int *const type = (int *)(message + 0x20), *const key = (int *)(message + 0x24);
    if (*type == 13 && (*key == LB_BUTTON || *key == RB_BUTTON)) {
        const char *const menu = screen_of(screen);
        if (menu && menu != screen && *(const int *)(menu + 0x1c30) == 1 && menu[0x1c84] & 1) { /* on one of the tabs, not on a page further in */
            const int left = *key == LB_BUTTON;
            *type = left ? 2 : 4; *key = left ? 10 : 11;
        }
    } else if (*type == 13 && *key == X_BUTTON && is_settings(screen)) { g_news = 1; return 1; }
    else if (*type == 13 && *key == Y_BUTTON && is_tab(screen)) { open_guide(*(const int *)(message + 0x14)); return 1; }
    return g_tab_input(screen, message);
}
static int key_text(void *keys, int id, unsigned short *out) /* the bottom line: "A Select   B Back" */
{
    if (id == ID_GUIDE) { out[0] = k_bt_sign[B_Y]; bt_put(out, 1, " Guide"); return 1; }
    const int is = g_key_text(keys, id, out);
    if (!(is & 1)) return is;
    const char *const screen = screen_of(keys);
    int n = 0;
    if (is_main_menu(screen)) { /* once signed in online the game has Y for friends there, who are in the Guide too */
        while (n < 200 && out[n] && out[n] != k_bt_sign[B_Y]) n++;
        if (n < 200 && out[n]) { while (n && out[n - 1] == ' ') n--; out[n] = 0; }
        return is;
    }
    if (lobby(screen) >= 0) { /* its bottom line is the one with B; Y Friends in it becomes Y Guide */
        int b = 0, y = -1;
        for (; n < 200 && out[n]; n++) { if (out[n] == k_bt_sign[B_B]) b = 1; if (out[n] == k_bt_sign[B_Y] && y < 0) y = n; }
        if (!b || n >= 200) return is;
        if (y >= 0) n = y; else n = bt_put(out, n, "   ");
        out[n++] = k_bt_sign[B_Y]; bt_put(out, n, " Guide");
        return is;
    }
    if (!is_tab(screen)) return is;
    while (n < 200 && out[n]) n++;
    if (!n || n >= 200) return is;
    n = bt_put(out, n, "   "); if (is_settings(screen)) { out[n++] = k_bt_sign[B_X]; n = bt_put(out, n, " What's New   "); } out[n++] = k_bt_sign[B_Y]; bt_put(out, n, " Guide");
    return is;
}
static int extend_tabs(void)
{
    void *was = 0;
    int all = stand_in(0x124bf98, 0x9be278, (void *)key_text, (void **)&g_key_text);
    g_tab_input = (message_fn)(g_base + 0xa90c18);
    for (int i = 0; i < 6; i++) all &= stand_in(k_tabs[i] + 0x158, 0xa90c18, (void *)tab_input, &was);
    for (int i = 0; i < 5; i++) all &= stand_in(k_lobbies[i].table + 0x158, k_lobbies[i].input, (void *)lobby_input, &was);
    return all;
}
__attribute__((visibility("default"))) u8 Java_io_github_summers_1aaron_halo3_Tuning_fresh(void **env, void *cls) { return __atomic_exchange_n(&g_news, 0, __ATOMIC_ACQ_REL) != 0; }
/* ---- the Button Layout screen ----
 * After the game's six layouts come CUSTOM 1 and CUSTOM 2, which the list gets through a copy of its data's method table. A on one of
 * them opens its page of buttons (buttons.h): this same screen, with the picture, its words and the list put away and words of our
 * own in their place, so there is nothing to go wrong in coming and going. Words are asked for anew with every frame. */
enum { BUTTON = 13, TEXT = 0, BITMAP = 1, GROUP = 3, KEYS = 4, SPOTS = 13, PRESETS_NAME = 0x10a, WORDS = 0x4c, WORDS_ID = 0x40, WORDS_AT = 0x1c, TITLE = 0x10004, ID_WORD = ID_LAYOUT + 0x100 };
static void *g_layout_menus[4];
static void *g_layout_data[48], **g_layout_was;
static struct { const char *screen, *group; int added, hid; float right, down, beside[SPOTS]; } g_layout;
typedef int (*integer_fn)(void *, int, int, int *);
typedef int (*after_fn)(void *, int);
typedef char *(*core_fn)(void *);
static int layout_count(void *data) { return ((element_fn)g_layout_was[27])(data) + BT_LAYOUTS; }
static int g_layout_same = -1; /* the game's own layout that the player has, while a press of A on one of theirs goes through its code, which stores the one in view */
static int layout_integer(void *data, int element, int column, int *out)
{
    if (g_layout_same >= 0 && element >= BT_PRESETS && column == PRESETS_NAME) { *out = g_layout_same; return 1; }
    if (element >= BT_PRESETS && element < BT_PRESETS + BT_LAYOUTS && column == PRESETS_NAME) { *out = element; return 1; }
    return ((integer_fn)g_layout_was[11])(data, element, column, out);
}
static int layout_string_id(void *data, int element, int column, int *out)
{
    if (element < BT_PRESETS || element >= BT_PRESETS + BT_LAYOUTS) return ((string_id_fn)g_layout_was[13])(data, element, column, out);
    if (column == DISPLAY_GROUP) return ((string_id_fn)g_layout_was[13])(data, 0, column, out); /* the picture and words of the first */
    *out = ID_LAYOUT + element - BT_PRESETS;
    return 1;
}
static char *next_widget(void *link) { return ((char *(*)(void *))(g_base + 0x9c7b10))(link); }
#define EACH(w, parent) for (char *w = next_widget((parent) + 0x28); w; w = next_widget(w + 0x40))
static char *data_of(char *screen, const char *list)
{
    const int count = *(const int *)(screen + 0x2e0);
    for (int i = 0; list && i < count && i < 32; i++) {
        char *data = *(char **)(screen + 0x1e0 + 8 * i);
        if (*(const int *)(data + 8) == *(const int *)(list + 0x14c)) return data;
    }
    return 0;
}
static char *layout_list(char *screen) /* with our two in it */
{
    char *const list = list_of(screen, ITEMS), *const data = data_of(screen, list);
    if (!data) return 0;
    if (*(void ***)data != g_layout_data) {
        void **const was = *(void ***)data;
        if ((char *)was < g_base) return 0;
        for (int i = 0; i < 29; i++) g_layout_data[i] = was[i];
        g_layout_was = was;
        g_layout_data[27] = (void *)layout_count; g_layout_data[11] = (void *)layout_integer; g_layout_data[13] = (void *)layout_string_id;
        *(void ***)data = g_layout_data;
    }
    return list;
}
static int layout_seen(char *screen, const char *list) /* which is in view */
{
    char *const data = data_of(screen, list);
    if (!data) return -1;
    int at = METHOD(data, 0x30, element_fn)(data), value = -1;
    for (int left = *(const int *)(list + 0x160); left > 0 && at != -1; left--) at = METHOD(data, 0x38, after_fn)(data, at);
    return at != -1 && (METHOD(data, 0x58, integer_fn)(data, at, PRESETS_NAME, &value) & 1) ? value : -1;
}
static int layout_had(char *screen) /* the game's own that the player has */
{
    const int controller = ((int (*)(void *))(g_base + 0x9c9648))(screen);
    const int preset = controller >= 0 && controller < 4 ? *(const int *)(g_base + 0x14a14e0 + 0x9f0 * controller + 0x1c) : 0;
    return preset >= 0 && preset < BT_PRESETS ? preset : 0;
}
static void layout_preset(char *screen, u8 *table) { bt_preset(layout_had(screen), table); }
/* Everything has its place twice: as made for a screen of 1152 by 640, and as it is on this one. */
static void move_widget(char *w, float right, float down)
{
    char *const core = METHOD(w, 0x48, core_fn)(w);
    float *const at = (float *)(core + 0x10), *const made = (float *)(core + 0x20); /* left, right, top, bottom */
    const float wide = made[1] - made[0], scale = wide > 1.0f ? (at[1] - at[0]) / wide : 1.0f;
    made[0] += right; made[1] += right; made[2] += down; made[3] += down;
    at[0] += right * scale; at[1] += right * scale; at[2] += down * scale; at[3] += down * scale;
}
static void show_widget(char *w, int seen, int depth)
{
    *(u8 *)(w + 0xc) = (u8)seen;
    if (depth < 4) EACH(child, w) show_widget(child, seen, depth + 1);
}
static const char *group_words(char *screen, int which) /* the words of the picture for one of the six */
{
    const int count = *(const int *)(screen + 0x19c);
    const u32 at = *(const u32 *)(screen + 0x1a0);
    if (!at || which + 1 >= count) return 0;
    const char *group = tag_memory(at) + 0x6c * (which + 1);
    return *(const int *)(group + 0x48) > SPOTS && *(const u32 *)(group + 0x4c) ? tag_memory(*(const u32 *)(group + 0x4c)) : 0;
}
static void add_words(char *group, const char *words, int which)
{
    int block[WORDS / 4];
    float left, top;
    memcpy(block, words, WORDS);
    block[0x10 / 4] = *(const int *)(words + 7 * WORDS + 0x10) | (which >= BT_NONE_LIST ? 0x2000 : 0); /* starts at the left, as those to the right of the picture; room for more letters */
    block[WORDS_ID / 4] = ID_WORD + which;
    short *const at = (short *)((char *)block + WORDS_AT);
    at[0] = at[1] = 1; at[2] = 31; at[3] = which >= BT_NONE_LIST ? 901 : 401;
    char *const w = ((char *(*)(void *, const void *))(g_base + 0x9ca4f4))(group, block);
    bt_word_at(which, &left, &top);
    if (w) move_widget(w, left - 1.0f, top - 1.0f);
}
static void layout_update(char *screen, u32 time)
{
    own_suit();
    char *const list = layout_list(screen);
    const char *const words = group_words(screen, 0);
    const int seen = layout_seen(screen, list);
    if (seen >= 0) { u8 table[28]; layout_preset(screen, table); bt_show(seen, table); }
    unsigned down = 0;
    for (int pad = 0; pad < 4; pad++) for (int b = 0; b < 16; b++) if (*(const u8 *)(g_base + 0x12aa0d0 + 0x100 * pad + 12 * b + 2)) down |= 1u << b;
    bt_update((unsigned)(now() * 1000.0), down, g_rear_any);
    if (g_bt.changed) { g_bt.changed = 0; own_save(); }
    ((void (*)(void *, u32))g_layout_menus[1])(screen, time);

    char *const group = *(char **)(screen + 0x118);
    const int custom = g_bt.shown >= BT_PRESETS;
    if (g_layout.screen != screen) { memset(&g_layout, 0, sizeof g_layout); g_layout.screen = screen; }
    if (g_layout.group != group) { /* the words of the layout before fade out under the new ones: they go at once */
        EACH(g, screen) if (g == g_layout.group) show_widget(g, 0, 0);
        g_layout.group = group; g_layout.added = 0;
        for (int i = 0; i < SPOTS; i++) g_layout.beside[i] = 0.0f;
    }
    if (!group || !words) return;
    for (; g_layout.added < (custom ? BT_WORDS : 1); g_layout.added++) add_words(group, words, g_layout.added ? g_layout.added - 1 : BT_HINT);
    const char *const here = custom ? words : group_words(screen, g_bt.shown);
    static float colors[3][4] = { { 1.0f, 0.85f, 0.85f, 0.85f }, { 1.0f, 0.5f, 0.6f, 0.85f }, { 1.0f, 1.0f, 0.3f, 0.26f } };
    int n = 0;
    EACH(w, group) if (*(const int *)(w + 8) == TEXT) {
        float *const color = (float *)(METHOD(w, 0x48, core_fn)(w) + 0x3c);
        if (n < SPOTS) {
            unsigned short text[256];
            float want = 0.0f;
            if (here && bt_ours()) /* each of the six has them where its own words need them */
                want = (float)(((const short *)(words + n * WORDS + WORDS_AT))[1] - ((const short *)(here + n * WORDS + WORDS_AT))[1]) + bt_aside(n, bt_place(bt_view(), bt_view_more(), g_bt.cars, n, text));
            move_widget(w, want - g_layout.beside[n], 0.0f); g_layout.beside[n] = want;
            if (!n) memcpy(colors[BT_WHITE], color, 16);
        } else if (n == SPOTS) memcpy(colors[BT_BLUE], color, 16);
        else {
            const int which = n == SPOTS + 1 ? BT_HINT : n - SPOTS - 2;
            memcpy(color, colors[bt_word_color(which)], 16);
            show_widget(w, bt_word_seen(which), 0);
        }
        if (n <= SPOTS) show_widget(w, !g_bt.editing, 0);
        n++;
    }
    char *picture[2] = { 0, 0 };
    int have = 0;
    EACH(g, screen) {
        if (*(const int *)(g + 8) == KEYS) show_widget(g, 0, 0); /* Confirm and Cancel: ours say more */
        if (*(const int *)(g + 8) == GROUP && g != group && have < 2) EACH(w, g) if (*(const int *)(w + 8) == BITMAP && have < 2) picture[have++] = w;
    }
    if (have == 2) { /* the controller, and the bar behind the layout's name: it goes to the row that is being changed */
        float right, lower;
        bt_bar(&right, &lower);
        show_widget(picture[0], !g_bt.editing, 0);
        move_widget(picture[1], right - g_layout.right, lower - g_layout.down); g_layout.right = right; g_layout.down = lower;
    }
    if (list && (g_bt.editing || g_layout.hid)) { show_widget(list, !g_bt.editing, 0); g_layout.hid = g_bt.editing; }
}
static void layout_setup(char *screen)
{
    g_bt.shown = g_bt.cars = g_bt.editing = g_bt.waiting = 0;
    g_layout.screen = 0;
    char *const list = layout_list(screen);
    ((void (*)(void *))g_layout_menus[0])(screen);
    if (list && g_bt.layout) ((void (*)(void *, int, int, int))(g_base + 0x9bfff0))(list, PRESETS_NAME, BT_PRESETS + g_bt.layout - 1, 0);
}
static int layout_text(char *screen, int id, unsigned short *out)
{
    if (id == ID_LAYOUT || id == ID_LAYOUT + 1) { bt_put(out, 0, id & 1 ? "CUSTOM 2" : "CUSTOM 1"); return 1; }
    if (id >= ID_WORD && id < ID_WORD + BT_WORDS) { bt_word(id - ID_WORD, out); return 1; }
    if (id == TITLE && g_bt.editing) {
        const int done = ((int (*)(void *, int, unsigned short *))g_layout_menus[2])(screen, id, out);
        int n = 0;
        while (n < 200 && out[n]) n++;
        bt_put(out, n, g_bt.shown > BT_PRESETS ? " - CUSTOM 2" : " - CUSTOM 1");
        return done;
    }
    const char *const here = bt_ours() ? group_words(screen, g_bt.shown >= BT_PRESETS || g_bt.shown < 0 ? 0 : g_bt.shown) : 0;
    if (here) {
        if (g_bt.shown >= BT_PRESETS && id == *(const int *)(here + SPOTS * WORDS + WORDS_ID)) { out[0] = 0; return 1; }
        for (int i = 0; i < SPOTS; i++) if (id == *(const int *)(here + i * WORDS + WORDS_ID)) { bt_place(bt_view(), bt_view_more(), g_bt.cars, i, out); return 1; }
    }
    return ((int (*)(void *, int, unsigned short *))g_layout_menus[2])(screen, id, out);
}
static int layout_input(char *screen, const char *message)
{
    const int type = *(const int *)(message + 0x20), key = *(const int *)(message + 0x24);
    const int what = type == BUTTON ? key == 0 ? BT_A : key == 1 ? BT_B : key == 2 ? BT_X : key == 3 ? BT_Y : BT_OTHER : type == 1 ? BT_PREVIOUS : type == 3 ? BT_NEXT : type == 2 || type == 4 ? BT_ACROSS : BT_OTHER;
    u8 table[28];
    layout_preset(screen, table);
    if (bt_event(what, (unsigned)(now() * 1000.0), table)) return 1;
    if (what == BT_A && !g_bt.waiting && g_bt.shown >= 0) {
        bt_choose(g_bt.shown < BT_PRESETS ? 0 : g_bt.shown - BT_PRESETS + 1, table);
        if (g_bt.changed) { g_bt.changed = 0; own_save(); }
        if (g_bt.shown >= BT_PRESETS) g_layout_same = layout_had(screen);
    }
    const int done = ((message_fn)g_layout_menus[3])(screen, message); /* and back to Game Controls */
    g_layout_same = -1;
    return done;
}
static int extend_layouts(void)
{
    static const struct { u32 slot, original; } k[4] = { { 0x1252b58, 0xa90308 }, { 0x1252bf8, 0xa90c8c }, { 0x1252c38, 0x9c3ab8 }, { 0x1252c98, 0xa903c8 } };
    void *const mine[4] = { layout_setup, layout_update, layout_text, layout_input };
    for (int i = 0; i < 4; i++) if (*(char **)(g_base + k[i].slot) != g_base + k[i].original && *(void **)(g_base + k[i].slot) != mine[i]) return 0;
    if (mprotect(g_base + 0x1250000, 0x4000, 3)) return 0;
    for (int i = 0; i < 4; i++) { g_layout_menus[i] = g_base + k[i].original; *(void *volatile *)(g_base + k[i].slot) = mine[i]; }
    mprotect(g_base + 0x1250000, 0x4000, 1);
    return 1;
}
/* ---- "Really exit?" ----
 * B or Back in the main menu. The game has a dialog for B there, to sign out a player without a profile, which nobody has here:
 * the same one is used, with other words. Yes does what the menu's own Exit Game does. more_choice (more.s) starts it on Yes. */
enum { EXIT_DIALOG = 0x3000f, B_BUTTON = 1, BACK_BUTTON = 13, MAIN_WINDOW = 4 };
static void *g_exit_menus[4];
static volatile double g_menu_top, g_asked; /* when the main menu was last seen on top, and when the question was last put */
static volatile int g_back;
static int on_top(const void *screen)
{
    const int open = *(const volatile int *)(g_base + 0x14c0c20 + 4 * MAIN_WINDOW);
    return open > 0 && open <= 8 && *(const void *const *)(g_base + 0x14c0a80 + 0x50 * MAIN_WINDOW + 0x10 + 8 * (open - 1)) == screen;
}
static int ask(void *screen, int controller)
{
    if (*(const volatile u8 *)(g_base + 0x14c0c74) || *(const volatile float *)(g_base + 0x14c0c70) > 0.0001f) return 0; /* fading */
    if (now() - g_asked < 0.5) return 1;
    void *message = ((void *(*)(int, void *, int))(g_base + 0xaab050))(0x58, 0, 0);
    if (!message) return 0;
    const int name = *(const int *)((const char *)screen + 0x70);
    message = ((void *(*)(void *, int, int, int, int, int))(g_base + 0xaab934))(message, controller, MAIN_WINDOW, name, EXIT_DIALOG, name);
    ((void (*)(void *))(g_base + 0xa63ea8))(message);
    g_asked = now();
    return 1;
}
/* "Y Guide" at the right end of the menu's bottom line: a copy of the words there, which end at the box's edge instead. The game
 * makes that line anew as the player goes online or offline. */
static void menu_guide(char *screen)
{
    enum { LEFT = 8, RIGHT = 0x10, EDGE = 378, EDGE_SQUARE = 210 };
    const u32 at = *(const u32 *)(screen + 0x1ac);
    if (*(const int *)(screen + 0x1a8) < 1 || !at) return;
    const char *const line = tag_get(*(const u32 *)(tag_memory(at) + 0xc) & 0xffff);
    if (!line || *(const int *)(line + 0x3c) < 1 || !*(const u32 *)(line + 0x40)) return;
    EACH(keys, screen) if (*(const int *)(keys + 8) == KEYS) {
        int words = 0, ours = 0;
        EACH(w, keys) if (*(const int *)(w + 8) == TEXT) { if (words++) ours = 1; }
        if (words != 1 || ours) continue;
        int block[WORDS / 4];
        memcpy(block, tag_memory(*(const u32 *)(line + 0x40)), WORDS);
        block[0x10 / 4] = (block[0x10 / 4] & ~LEFT) | RIGHT;
        block[WORDS_ID / 4] = ID_GUIDE;
        short *const place = (short *)((char *)block + WORDS_AT); /* top, left, bottom, right; and for a square screen */
        place[3] = EDGE; place[7] = EDGE_SQUARE;
        ((char *(*)(void *, const void *))(g_base + 0x9ca4f4))(keys, block);
    }
}
static int menu_input(void *screen, const char *message)
{
    const int button = *(const int *)(message + 0x24);
    if (*(const int *)(message + 0x20) == BUTTON && button == Y_BUTTON && !*(const volatile u8 *)(g_base + 0x14c0c74) && *(const volatile float *)(g_base + 0x14c0c70) <= 0.0001f) { open_guide(*(const int *)(message + 0x14)); return 1; }
    if (*(const int *)(message + 0x20) == BUTTON && (button == B_BUTTON || button == BACK_BUTTON) && ask(screen, *(const int *)(message + 0x14))) return 1;
    return ((message_fn)g_exit_menus[0])(screen, message);
}
static int menu_answer(void *screen, const char *message)
{
    if (*(const int *)(message + 0x24) != EXIT_DIALOG) return ((message_fn)g_exit_menus[1])(screen, message);
    int *const leaving = (int *)(g_base + 0x14bcc94);
    if (*(const int *)(message + 0x20) == 0 && *leaving == -1) {
        *(volatile u8 *)(g_base + 0x14c0c74) = 1; /* fade out */
        *leaving = (*(int (**)(void))(g_base + 0x1278558))();
    }
    return 1;
}
static void menu_update(void *screen, u32 time)
{
    if (on_top(screen)) {
        g_menu_top = now();
        if (g_back) ask(screen, 0);
    }
    g_back = 0;
    menu_guide(screen);
    alone_menu(screen, on_top(screen));
    ((void (*)(void *, u32))g_exit_menus[2])(screen, time);
}
static int dialog_text(void *screen, int id, unsigned short *out)
{
    const char *text = 0;
    if (*(const int *)((const char *)screen + 0x1bb8) == EXIT_DIALOG) {
        if (id == EXIT_DIALOG) text = "This closes Halo 3.";
        else if (id == *(const int *)((const char *)screen + 0x1bc0)) text = "REALLY EXIT?";
    }
    if (!text) return ((int (*)(void *, int, unsigned short *))g_exit_menus[3])(screen, id, out);
    for (int i = 0; ; i++) { out[i] = (u8)text[i]; if (!text[i]) return 1; }
}
/* Android's own Back, which would otherwise close the game's window at once. 1: it is the main menu's, or the question is open. */
__attribute__((visibility("default"))) u8 Java_io_github_summers_1aaron_halo3_Tuning_back(void **env, void *cls)
{
    if (!g_base || !g_exit_menus[2]) return 0;
    const double time = now();
    if (time - g_menu_top < 0.5) { g_back = 1; return 1; }
    return 0;
}
static int extend_exit(void)
{
    static const struct { u32 slot, original; } k[4] = { { 0x1251488, 0xa395e4 }, { 0x1251490, 0xa39550 }, { 0x12513e8, 0xa38e38 }, { 0x124d1f8, 0x9c3ab8 } };
    void *const mine[4] = { menu_input, menu_answer, menu_update, dialog_text };
    if (*(void **)(g_base + k[0].slot) == mine[0]) return 1;
    for (int i = 0; i < 4; i++) if (*(char **)(g_base + k[i].slot) != g_base + k[i].original) return 0;
    for (int i = 0; i < 4; i++) {
        void *volatile *const slot = (void *volatile *)(g_base + k[i].slot);
        const u64 page = (u64)slot & ~0x3fffull;
        g_exit_menus[i] = *slot;
        if (mprotect((void *)page, 0x4000, 3)) return 0;
        *slot = mine[i];
        mprotect((void *)page, 0x4000, 1);
    }
    return 1;
}
__attribute__((visibility("default"))) u8 Java_io_github_summers_1aaron_halo3_Tuning_leaving(void **env, void *cls)
{
    static int ready;
    const int since = g_base ? *(const volatile int *)(g_base + 0x14bcc94) : 0;
    if (since == -1) ready = 1; /* the menus have started */
    return ready && since != -1 && since != 0;
}
static int extend_menus(void)
{
    static const struct { u32 slot, original; } k[6] = {
        { 0x1263680, 0xfe86d4 }, { 0x1263678, 0xfe8074 }, { 0x1252ac0, 0x9c27d0 }, { 0x1252ab8, 0xa8c374 },
        { 0x1251448, 0x9c3e08 }, { 0x1251428, 0x9c3ab8 } };
    void *const mine[6] = { page_load, page_setup, controls_load, controls_setup, main_setup, main_text };
    for (int i = 0; i < 6; i++) if (*(char **)(g_base + k[i].slot) != g_base + k[i].original &&
                                    *(void **)(g_base + k[i].slot) != mine[i]) return 0;
    if (mprotect(g_base + 0x1250000, 0x4000, 3) || mprotect(g_base + 0x1260000, 0x4000, 3)) return 0;
    for (int i = 0; i < 6; i++) { g_menus[i] = g_base + k[i].original; *(void *volatile *)(g_base + k[i].slot) = mine[i]; }
    mprotect(g_base + 0x1250000, 0x4000, 1);
    mprotect(g_base + 0x1260000, 0x4000, 1);
    return 1;
}
/* These functions are only reached through their classes' method tables, so the tables get ours instead. */
static int extend_controls(void)
{
    static const struct { u32 slot, original; } k[5] = {
        { 0x12503e8, 0xa90200 }, { 0x1250378, 0xa8fffc }, { 0x1250458, 0xa8b6bc }, { 0x1252a98, 0xa8cba0 }, { 0x1252af0, 0xa8d28c } };
    void *const mine[5] = { controls_count, controls_string_id, sidebar_string_id, controls_text, controls_chosen };
    for (int i = 0; i < 5; i++) if (*(char **)(g_base + k[i].slot) != g_base + k[i].original &&
                                    *(void **)(g_base + k[i].slot) != mine[i]) return 0;
    if (mprotect(g_base + 0x1250000, 0x4000, 3)) return 0;
    for (int i = 0; i < 5; i++) { g_original[i] = g_base + k[i].original; *(void *volatile *)(g_base + k[i].slot) = mine[i]; }
    mprotect(g_base + 0x1250000, 0x4000, 1);
    return 1;
}

static void copy_string(void **env, void *s, char *out, u64 cap)
{
    void **f = *(void ***)env;
    out[0] = 0;
    if (!s) return;
    const char *p = ((const char *(*)(void *, void *, u8 *))f[169])(env, s, 0); /* GetStringUTFChars */
    if (!p) return;
    put(out, cap, p);
    ((void (*)(void *, void *, const char *))f[170])(env, s, p);
}
/* Called once the settings are in, on a thread of its own. */
__attribute__((visibility("default"))) void Java_io_github_summers_1aaron_halo3_Tuning_prepare(void **env, void *cls)
{
    static u8 once;
    if (g_base && !__atomic_test_and_set(&once, __ATOMIC_ACQ_REL)) rattle_load();
}
/* Whether the main menu is on top, with nothing over it: the moment to ask about a newer release. */
__attribute__((visibility("default"))) u8 Java_io_github_summers_1aaron_halo3_Tuning_menu(void **env, void *cls)
{
    return g_base && g_exit_menus[2] && now() - g_menu_top < 0.5;
}
__attribute__((visibility("default"))) void Java_io_github_summers_1aaron_halo3_UsbPad_take(void **env, void *cls, void *ids)
{
    int id[32];
    void **f = *(void ***)env;
    int count = ((int (*)(void *, void *))f[171])(env, ids); /* GetArrayLength */
    if (count > 32) count = 32;
    if (count > 0) ((void (*)(void *, void *, int, int, int *))f[203])(env, ids, 0, count, id); /* GetIntArrayRegion */
    if (g_base) usb_take(id, count);
}
__attribute__((visibility("default"))) void Java_io_github_summers_1aaron_halo3_UsbPad_give(void **env, void *cls, u8 gone) { if (g_base) usb_give(gone); }
/* Android has taken a device away. */
__attribute__((visibility("default"))) void Java_io_github_summers_1aaron_halo3_UsbPad_gone(void **env, void *cls, int id)
{
    if (!g_base || id == USB_PAD) return;
    seats_lock(1);
    for (int i = 0; i < 4; i++) if (seats()[i].connected && seats()[i].device == id) vacate(&seats()[i]);
    seats_lock(0);
}
__attribute__((visibility("default"))) u8 Java_io_github_summers_1aaron_halo3_UsbPad_says(void **env, void *cls, int buttons, int triggers, int left, int right)
{
    return g_base && usb_says(buttons, triggers, left, right);
}
__attribute__((visibility("default"))) int Java_io_github_summers_1aaron_halo3_Pads_seated(void **env, void *cls, int seat) { return g_base ? pad_seated(seat) : 0; }
__attribute__((visibility("default"))) int Java_io_github_summers_1aaron_halo3_Pads_stir(void **env, void *cls, int seat) { return g_base ? pad_motors(seat) : 0; }
__attribute__((visibility("default"))) void Java_io_github_summers_1aaron_halo3_Pads_moved(void **env, void *cls, int seats, int apart) { g_moving = seats & 15; g_apart = seats & apart & 15; }
__attribute__((visibility("default"))) int Java_io_github_summers_1aaron_halo3_UsbPad_motors(void **env, void *cls) { return g_base ? usb_motors() : 0; }
#include "sync.h"
#include "late.h"
/* VSync is on or on Auto, and Java has told of the screen's beat (Sync.java). */
static volatile int g_limit;
static int sync_wanted(void)
{
    const int set = *(const volatile int *)(g_base + 0x45fd578);
    g_sync.adapts = set < 0;
    return *(const volatile int *)(g_base + 0x45ee0c4) && set;
}
static int sync_known(void) { return sync_wanted() && g_sync.period > 0; }
static int sync_on(void) { return sync_known() && !sync_free(g_limit); }
static int sync_limit(int limit) { g_limit = limit; return sync_on() ? sync_rate(limit) : limit; } /* for the frame rate limit, wherever the game asks for it */
/* Frames that begin as late as they may (late.h). What it has to know comes by the pointers the port calls Vulkan through: when the
 * drawing waits for the GPU (0x1082d48, as each frame is begun), and when a frame goes to it. */
static int (*g_vk_wait)(void *, u32, void *const *, u32, u64), (*g_vk_submit)(void *, u32, const void *, void *), (*g_vk_submit2)(void *, u32, const void *, void *), (*g_vk_status)(void *, void *);
static void *volatile g_vk_device;
static long clock_ns(void) { long t[2] = { 0, 0 }; clock_gettime(1, t); return t[0] * 1000000000L + t[1]; }
static void late_lock(int on)
{
    if (!on) { __atomic_clear(&g_late.lock, __ATOMIC_RELEASE); return; }
    while (__atomic_test_and_set(&g_late.lock, __ATOMIC_ACQUIRE)) __asm__ volatile("yield");
}
static int vk_wait(void *device, u32 count, void *const *fences, u32 all, u64 most)
{
    if ((char *)__builtin_return_address(0) != g_base + 0x1082d4c) return g_vk_wait(device, count, fences, all, most);
    const long from = clock_ns();
    const int done = g_vk_wait(device, count, fences, all, most);
    const long to = clock_ns();
    late_lock(1);
    if (done) late_reset(); else late_waited(fences[0], from, to);
    late_lock(0);
    return done;
}
static void vk_goes(void *fence)
{
    if (!fence) return;
    late_lock(1);
    int ours = 0; /* other things go to the GPU too */
    for (int i = 0; i < g_late.drawing; i++) ours |= g_late.drawn[i].fence == fence;
    if (ours) {
        void *const last = late_last();
        late_handed(fence, clock_ns(), last && (last == g_late.passed || g_vk_status(g_vk_device, last) == 0), g_sync.gpu);
    }
    late_lock(0);
}
static int vk_submit(void *queue, u32 count, const void *what, void *fence) { vk_goes(fence); return g_vk_submit(queue, count, what, fence); }
static int vk_submit2(void *queue, u32 count, const void *what, void *fence) { vk_goes(fence); return g_vk_submit2(queue, count, what, fence); }
static void vk_take(char *vk)
{
    void **const wait = (void **)(vk + 0x160), **const submit = (void **)(vk + 0x110), **const submit2 = (void **)(vk + 0x450);
    void *const status = *(void **)(vk + 0x170), *const device = *(void **)(vk + 0x5f8);
    if (*wait == (void *)vk_wait || !*wait || !*submit || !status || !device) return;
    late_lock(1); late_reset(); g_late.passed = 0; late_lock(0);
    *(void **)&g_vk_status = status; g_vk_device = device;
    *(void **)&g_vk_wait = *wait; *(void **)&g_vk_submit = *submit; *(void **)&g_vk_submit2 = *submit2;
    __atomic_store_n(submit, (void *)vk_submit, __ATOMIC_RELEASE);
    if (*submit2) __atomic_store_n(submit2, (void *)vk_submit2, __ATOMIC_RELEASE);
    __atomic_store_n(wait, (void *)vk_wait, __ATOMIC_RELEASE);
}
__attribute__((visibility("hidden"))) void sync_gpu(float ms, char *vk) { g_sync.gpu = ms; vk_take(vk); }
__attribute__((visibility("hidden"))) long sync_time(long shown, long late) /* a frame is handed over: when it is to be on the screen */
{
    if (!sync_on()) { g_sync.due = 0; return 0; }
    long t[2] = { 0, 0 }; clock_gettime(1, t);
    return sync_due(t[0] * 1000000000L + t[1], shown, g_limit, late);
}
/* The game's two clocks wait here, each by its own count of 50 million a second: the main loop's stands still while the game is away. */
static void (*g_sleep)(long), (*g_blank)(long);
static int sync_ours(void) { return *(const volatile int *)(g_base + 0x45ee0c4) && g_limit > 0; } /* once the settings are in */
static long sync_ask(struct sync_clock *c, u64 count, long until, int loop)
{
    const int on = sync_on();
    const long step = !on && !sync_ours() ? 0 : loop ? sync_each(g_limit, on) : sync_blanks(g_limit, on);
    long at = 0;
    ((int (*)(long *))(g_base + count))(&at);
    return sync_until(c, until * 20, at * 20, clock_ns(), on, step, loop) / 20;
}
static void loop_until(long until) { g_sleep(sync_ask(&g_sync.loop, 0x117d710, until, 1)); }
/* The loop asks for the time with every frame, whether it is early or late (0xb0f414), right before the controllers are read. */
static int (*g_loop_clock)(long *);
static int loop_clock(long *at)
{
    const int is = g_loop_clock(at);
    if ((char *)__builtin_return_address(0) != g_base + 0xb0f418 || sync_on() || !g_sleep) return is;
    const long time = clock_ns();
    late_lock(1);
    const long to = late_begin(time);
    late_lock(0);
    if (to <= time) return is;
    g_sleep(*at + (to - time) / 20);
    return g_loop_clock(at);
}
static void blank_until(long until) { g_blank(sync_ask(&g_sync.blank, 0x112c604, until, 0)); }
/* A frame is drawn, and the game is about to wait for a blank: it waits for its turn here instead. */
static volatile int g_waited;
__attribute__((visibility("hidden"))) int sync_ready(int limit, long target) /* `limit`: 1000 or more, and the game does not wait */
{
    const int on = sync_on();
    const long step = on || sync_ours() ? sync_each(g_limit, on) : 0;
    if (!target || !step || !g_blank || limit > 999) { g_waited = 0; return limit; }
    const long time = clock_ns(), to = sync_turn(time, step);
    if (to > time && to < time + 100000000L) {
        long at = 0;
        ((int (*)(long *))(g_base + 0x112c604))(&at);
        g_blank(at + (to - time) / 20);
    }
    g_waited = 1;
    return 1000;
}
/* Next it would wait until there was a blank since the last frame: this is how many it wants. */
static u32 (*g_wants)(void);
static u32 worked(void)
{
    const u32 blanks = g_wants();
    if (!g_waited) return blanks;
    g_waited = 0;
    /* The loop's next wait starts from here, half a frame on, so that it always has one to do: by its own count it may think it is late. */
    long at = 0;
    ((int (*)(long *))(g_base + 0x117d710))(&at);
    if (*(const int *)(g_base + 0x1534ed0)) *(long *)(g_base + 0x1534ec8) = at + sync_each(g_limit, sync_on()) / 40;
    *(volatile u32 *)(g_base + 0x2ee32fc) = *(volatile u32 *)(g_base + 0x2ee32f8) - 8; /* it has waited */
    return blanks;
}
/* One of the pointers that the port's parts call each other through. */
static int stand_in(u64 at, u64 usual, void *ours, void **was)
{
    void *volatile *const slot = (void *volatile *)(g_base + at);
    if (*slot == ours) return 1;
    const u64 page = (u64)slot & ~0x3fffull;
    if ((char *)*slot != g_base + usual || mprotect((void *)page, 0x4000, 3)) return 0;
    *was = (void *)*slot;
    *slot = ours;
    mprotect((void *)page, 0x4000, 1);
    return 1;
}
__attribute__((visibility("default"))) int Java_io_github_summers_1aaron_halo3_Sync_follows(void **env, void *cls) { return g_base ? sync_wanted() : 0; }
/* For the graph: refreshes a frame, -1 while Auto lets it run free, or 0: VSync is off. */
__attribute__((visibility("default"))) int Java_io_github_summers_1aaron_halo3_Sync_every(void **env, void *cls) { return g_base && sync_known() ? sync_on() ? sync_every(g_limit) : -1 : 0; }
__attribute__((visibility("default"))) void Java_io_github_summers_1aaron_halo3_Sync_beat(void **env, void *cls, long time, long period)
{
    if (period > 0) g_sync.base = time;
    g_sync.period = period > 2000000 && period < 50000000 ? period : 0;
}
/* How long before it is seen Android has to have a frame, as it says from version 13 on. */
__attribute__((visibility("default"))) void Java_io_github_summers_1aaron_halo3_Sync_lead(void **env, void *cls, long lead) { g_sync.lead = lead > 500000 && lead < 40000000 ? lead : 0; }
/* Every frame the port shows goes through one pointer (0x127c680). The time between two is noted here, in microseconds. */
enum { TIMES = 1024 };
static volatile int g_times[TIMES];
static volatile u32 g_timed;
static void (*g_show)(void *);
static void show(void *front)
{
    static double before;
    if (sync_known()) { long t[2] = { 0, 0 }; clock_gettime(1, t); sync_frame(t[0] * 1000000000L + t[1], g_limit); }
    g_show(front);
    if (g_value[METER] != 2) { before = 0.0; g_timed = 0; return; }
    const double time = now(), took = (time - before) * 1e6;
    if (before > 0.0 && took >= 0.0) {
        const u32 n = g_timed;
        g_times[n % TIMES] = took < 1e6 ? (int)took : 1000000;
        __atomic_store_n(&g_timed, n + 1, __ATOMIC_RELEASE);
    }
    before = time;
}
static int extend_rears(void)
{
    if (!g_source) {
        void *const android = dlopen("libandroid.so", 2);
        *(void **)&g_scan_code = android ? dlsym(android, "AKeyEvent_getScanCode") : 0;
        *(void **)&g_key_flags = android ? dlsym(android, "AKeyEvent_getFlags") : 0;
        void **const slot = (void **)(g_base + 0x127ec30); /* AInputEvent_getSource, asked for each event */
        if (mprotect((void *)((u64)slot & ~0x3fffull), 0x4000, 3)) return 0;
        *(void **)&g_source = *slot;
        *slot = (void *)rear_source;
        mprotect((void *)((u64)slot & ~0x3fffull), 0x4000, 1);
    }
    return stand_in(0x127a048, 0x9b7108, (void *)buttons_update, (void **)&g_buttons);
}
static int extend_show(void)
{
    const int beat = stand_in(0x127aed8, 0x117d7b4, (void *)loop_until, (void **)&g_sleep) & stand_in(0x127dd98, 0x112c968, (void *)blank_until, (void **)&g_blank)
        & stand_in(0x127dd90, 0x10cbba0, (void *)worked, (void **)&g_wants) & stand_in(0x127aed0, 0x117d710, (void *)loop_clock, (void **)&g_loop_clock);
    return stand_in(0x127c680, 0x10c7ce8, (void *)show, (void **)&g_show) & beat;
}
/* The last three seconds of them, or as many as fit, the newest first; how many, or -1 while the graph is off. */
__attribute__((visibility("default"))) int Java_io_github_summers_1aaron_halo3_Meter_times(void ***env, void *cls, void *out)
{
    static int copy[TIMES];
    if (!g_base || g_value[METER] != 2) return -1;
    const u32 end = __atomic_load_n(&g_timed, __ATOMIC_ACQUIRE);
    int n = 0, sum = 0;
    while (n < TIMES - 64 && (u32)n < end && sum < 3000000) { copy[n] = g_times[(end - 1 - (u32)n) % TIMES]; sum += copy[n++]; }
    if (n > 0) ((void (*)(void *, void *, int, int, const int *))(*env)[211])(env, out, 0, n, copy); /* SetIntArrayRegion */
    return n;
}
/* The port counts the frames it has shown, for its vertical blank. */
__attribute__((visibility("default"))) int Java_io_github_summers_1aaron_halo3_Meter_frames(void **env, void *cls) { return g_base && g_value[METER] ? *(const volatile int *)(g_base + 0x2ee32f0) & 0x7fffffff : -1; }
__attribute__((visibility("default"))) int Java_io_github_summers_1aaron_halo3_Shake_wanted(void **env, void *cls) { return g_base ? device_motor() : -1; }
__attribute__((visibility("default"))) int Java_io_github_summers_1aaron_halo3_UsbPad_back(void **env, void *cls, int fd, int number) { return usb_back(fd, number); }
__attribute__((visibility("default"))) void Java_io_github_summers_1aaron_halo3_Tuning_tilt(void **env, void *cls, u8 gravity, int rotation, long time, float x, float y, float z)
{
    tilt(gravity, rotation, time, x, y, z);
}
/* Before `apply`, which takes them over. */
__attribute__((visibility("default"))) void Java_io_github_summers_1aaron_halo3_Tuning_levels(void **env, void *cls, int music, int voices, int footsteps, int gyro_x, int gyro_y, int rumble, int device, int meter)
{
    g_levels[0] = music; g_levels[1] = voices; g_levels[2] = footsteps; g_levels[3] = gyro_x; g_levels[4] = gyro_y; g_levels[5] = rumble; g_levels[6] = device; g_levels[7] = meter;
}
__attribute__((visibility("default"))) void Java_io_github_summers_1aaron_halo3_Tuning_reticle(void **env, void *cls, int size, int growth) { g_reticle_size = size; g_growth = growth; }
__attribute__((visibility("default"))) void Java_io_github_summers_1aaron_halo3_Tuning_extras(void **env, void *cls, int center, int armor, int level) { g_center = center; g_armor = armor; g_level = level; }
__attribute__((visibility("default"))) void Java_io_github_summers_1aaron_halo3_Tuning_vibration(void **env, void *cls, int by) { g_vibrate = by; }
__attribute__((visibility("default"))) void Java_io_github_summers_1aaron_halo3_Shake_found(void **env, void *cls) { g_motor = 1; }
__attribute__((visibility("default"))) void Java_io_github_summers_1aaron_halo3_Tuning_aiming(void **env, void *cls, int when, int gyro)
{
    g_aiming[0] = when; g_aiming[1] = gyro;
}
__attribute__((visibility("default")))
int Java_io_github_summers_1aaron_halo3_Tuning_apply(void **env, void *cls, void *settings, void *maps,
    int left, int right, int fov, int weapon, int guns, int tap, int aim, int flash, int sprinting, int distant, int sights, int recoil)
{
    const int in[COUNT] = { left, right, fov, weapon, guns, tap, aim, flash, sprinting, distant, sights, recoil, g_levels[0], g_levels[1], g_levels[2], g_levels[3], g_levels[4], g_levels[5], g_levels[6], g_levels[7], g_aiming[0], g_aiming[1], g_vibrate, g_reticle_size, g_growth, g_center, g_armor, g_level };
    void *h = dlopen("libhalo3.so", 2 | 4); /* RTLD_NOW | RTLD_NOLOAD */
    if (!h) return 1;
    char *entry = dlsym(h, "ANativeActivity_onCreate");
    if (!entry) return 2;
    g_base = entry - 0x11b3054;
    g_pad = (struct pad *)(g_base + 0x1362460);
    if (((u64)g_base & 0xfff) || g_pad->magic != 0x3b465a44u) return 3;
    copy_string(env, settings, g_file, sizeof g_file);
    copy_string(env, maps, g_maps, sizeof g_maps);
    for (int i = 0; i < COUNT; i++) {
        const int ok = in[i] >= k_rows[i].low && in[i] <= k_rows[i].high && (in[i] - k_rows[i].low) % k_rows[i].step == 0;
        g_value[i] = ok ? in[i] : k_rows[i].fallback;
    }
    if (g_value[WEAPON] > 0 && g_value[WEAPON] < WEAPON_LEAST) g_value[WEAPON] = 10; /* 1 was once the standard size */
    publish();
    own_load();
    own_suit();
    g_unlock = g_base + 0x9d5460;
    g_hooks[0] = hook_count; g_hooks[1] = hook_read; g_hooks[2] = hook_change; g_hooks[3] = hook_loop; g_hooks[4] = hook_cap; g_hooks[5] = hook_tab; g_hooks[6] = hook_fire; g_hooks[7] = hook_mix; g_hooks[8] = hook_simple; g_hooks[9] = hook_speed; g_hooks[10] = hook_delay; g_hooks[11] = hook_clear; g_hooks[12] = hook_bob;
    g_hooks[13] = hook_settle; g_hooks[14] = hook_pose; g_hooks[15] = hook_reticle; g_hooks[16] = hook_shot; g_hooks[17] = hook_spread; g_hooks[18] = hook_born; g_hooks[19] = rumbled; g_hooks[20] = hook_unlock; g_hooks[21] = hook_dress;
    g_next = g_base + 0xf96a24;
    g_hooks[22] = bots_text; g_hooks[23] = bots_setting; g_hooks[24] = bots_choice; g_hooks[25] = bots_set; g_hooks[26] = hook_name; g_hooks[27] = hook_next; g_hooks[28] = hook_sway; g_hooks[29] = hook_first; g_hooks[30] = hook_team; g_hooks[31] = hook_keep; g_hooks[32] = sync_limit; g_hooks[33] = hook_gpu; g_hooks[34] = hook_due; g_hooks[35] = hook_ready; g_hooks[36] = hook_felt; g_hooks[37] = (void *)aim_help; g_hooks[38] = (void *)window_focus; g_hooks[39] = (void *)profiles_made; g_hooks[40] = (void *)guide_items; g_hooks[41] = (void *)guide_chosen; g_hooks[42] = hook_eyes; g_hooks[43] = hook_held; g_hooks[44] = (void *)whose; g_hooks[45] = (void *)solo_save;
    __atomic_store_n(&g_pad->hooks, (void *const *)g_hooks, __ATOMIC_RELEASE);
    extend_input();
    if (!extend_hud()) __android_log_write(5, "Halo3Tuning", "No soft edges while aiming");
    if (!extend_show()) __android_log_write(5, "Halo3Tuning", "No graph of frame times, or no VSync by the screen");
    if (!extend_exit()) __android_log_write(5, "Halo3Tuning", "No question before leaving");
    if (!extend_menus()) __android_log_write(5, "Halo3Tuning", "Menu rows not added");
    if (!extend_rears()) __android_log_write(5, "Halo3Tuning", "Only the usual buttons");
    if (!extend_layouts()) __android_log_write(5, "Halo3Tuning", "No layouts of the player's own");
    if (!extend_tabs()) __android_log_write(5, "Halo3Tuning", "No LB and RB for the tabs, or no Y in Settings");
    if (!extend_name()) __android_log_write(5, "Halo3Tuning", "No names for profiles");
    if (!extend_settings()) __android_log_write(5, "Halo3Tuning", "No last row in Settings");
    if (!extend_controls()) { __android_log_write(5, "Halo3Tuning", "Game Controls rows not added"); return 4; }
    return 0;
}
