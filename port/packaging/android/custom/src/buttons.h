/* ---- the player's own button layouts: CUSTOM 1 and CUSTOM 2 ----
 * What each row of the table is, which button does it, and what the Button Layout screen says and does while they are chosen.
 * This part has no calls out of it, so that it can be tried in the engine as well as here. Buttons are the game's own numbers. */
enum { B_LT, B_RT, B_UP, B_DOWN, B_LEFT, B_RIGHT, B_START, B_BACK, B_L3, B_R3, B_A, B_B, B_X, B_Y, B_LB, B_RB, B_NONE, B_REAR = B_NONE }; /* and from B_REAR + 1 on those below */
/* Buttons that the game's own controller does not have, most of them on the back. Not every one is seen here: many controllers have theirs
 * copy one of the others, by themselves. They come second: what a row has of these it has besides its button. */
enum { BT_REARS = 36, BT_MISSED = 6000 };
static int bt_rear_of(int key, int scan) /* by Android's number, or the kernel's where Android has none: 1 and up, 0 for any other */
{
    if (key == 98 || key == 101) return key == 98 ? 1 : 2;      /* BUTTON_C, BUTTON_Z: the AYN Odin's M1 and M2 */
    if (key >= 188 && key <= 203) return 3 + key - 188;         /* BUTTON_1 to 16 */
    if (key >= 313 && key <= 316) return 19 + key - 313;        /* MACRO_1 to 4 */
    if (key) return 0;
    if (scan == 0x132 || scan == 0x135) return scan == 0x132 ? 1 : 2;
    if (scan >= 0x2c0 && scan <= 0x2c9) return 23 + scan - 0x2c0; /* BTN_TRIGGER_HAPPY1 to 10; 5 to 8 are an Xbox Elite's paddles */
    return scan >= 0x224 && scan <= 0x227 ? 33 + scan - 0x224 : 0; /* BTN_GRIPL, R, L2, R2 */
}
enum { ON_SHOOT, ON_AIM, ON_GRENADE, ON_SWITCH, ON_USE, ON_SWAP, ON_MELEE, ON_JUMP, ON_EQUIP, ON_CROUCH, ON_SPRINT, ON_ZOOM, ON_LIGHT,
       IN_SHOOT, IN_BOOST, IN_SECOND, IN_BRAKE, IN_DOWN, IN_USE, IN_ZOOM, IN_LIGHT, BT_ROWS, BT_FOOT = IN_SHOOT };
enum { BT_LAYOUTS = 2, BT_PRESETS = 6, BT_WAIT = 5000, BT_SURE = 4000 };
static const struct { const char *name, *label; signed char action; } k_bt[BT_ROWS] = { /* in the table, on the picture, and the game's number for it */
    { "Shoot", "Shoot", 8 }, { "Aim", "Aim", 9 }, { "Throw Grenade", "Grenade", 7 }, { "Switch Grenade", "Switch Grenade", 1 }, { "Reload / Use", "Reload / Use", 3 }, { "Swap Weapon", "Swap Weapon", 2 },
    { "Melee", "Melee", 5 }, { "Jump", "Jump", 0 }, { "Equipment", "Equipment", 6 }, { "Crouch", "Crouch", 13 }, { "Sprint", "Sprint", -1 }, { "Helmet Zoom", "Zoom", 14 }, { "Flashlight", "Flashlight", 17 },
    { "Shoot", "Shoot", 8 }, { "Boost / Handbrake", "Boost / Handbrake", 9 }, { "Second Weapon", "Second Weapon", 10 }, { "Brake / Trick / Rise", "Brake / Trick / Rise", 0 }, { "Descend", "Descend", 13 },
    { "Get Out / Use", "Get Out / Use", 3 }, { "Zoom", "Zoom", 14 }, { "Headlights", "Headlights", 17 } };
static struct {
    int layout;                      /* the one in use: 0 one of the game's own, else 1 or 2 */
    u8 made[BT_LAYOUTS], aims[BT_LAYOUTS], runs[BT_LAYOUTS], was[BT_LAYOUTS]; /* ever used; made for aiming down the sights (2: not, but nothing had to move) and for sprinting (2: not known); what changed grenades while aiming was on, for the next time */
    u8 map[BT_LAYOUTS][BT_ROWS], more[BT_LAYOUTS][BT_ROWS]; /* which button does what, and which does too: the second is B_NONE where the first is */
    int sights, sprints;             /* those settings are on: they decide which rows there are */
    /* the screen */
    int shown, cars, editing, row, waiting, armed, changed; /* the list's element; the picture has the vehicles; on the page of buttons; its row; for a button; all were let go; to be saved */
    unsigned since, sure, missed;    /* missed: when nothing came */
    int odin;                        /* the device is one */
} g_bt;
static int bt_there(int row) { return row == ON_AIM ? g_bt.sights : row == ON_SPRINT ? g_bt.sprints : 1; }
/* The rows as one of the game's own layouts has them: `table` is the game's button for each of its actions. */
static void bt_from(const u8 *table, u8 *map)
{
    for (int i = 0; i < BT_ROWS; i++) map[i] = k_bt[i].action < 0 ? B_NONE : table[(int)k_bt[i].action];
    map[ON_SPRINT] = map[ON_CROUCH];
    if (g_bt.sights) { /* as aiming down the sights has it */
        map[ON_AIM] = table[8] == B_LT ? B_RT : B_LT; map[ON_GRENADE] = table[1]; map[ON_SWITCH] = B_LEFT;
        if (map[ON_MELEE] == map[ON_AIM]) map[ON_MELEE] = table[7]; /* Boxer: where its grenades were */
    }
    else map[ON_AIM] = B_NONE;
}
/* The game's own six, as it sets them up. */
static void bt_preset(int which, u8 *table)
{
    static const u8 usual[28] = { 10, 14, 13, 15, 14, 11, 12, 0, 1, 0, 11, 6, 7, 8, 9, 4, 5, 2, 10, 11, 3, 2, 4, 5, 15, 14, 2, 10 };
    static const signed char other[BT_PRESETS][17] = { { -1 }, { 7, 1, 8, 0, 9, 1, -1 }, { 5, 0, 7, 11, -1 }, { 5, 9, 14, 11, -1 }, { 5, 15, 3, 11, 0, 14, 1, 10, 10, 15, 4, 10, -1 },
        { 1, 12, 4, 12, 3, 11, 5, 15, 10, 15, 26, 14, 17, 14, 6, 2, -1 } };
    for (int i = 0; i < 28; i++) table[i] = usual[i];
    for (const signed char *o = other[which]; *o >= 0; o += 2) table[(int)o[0]] = (u8)o[1];
}
static int bt_has(const u8 *map, const u8 *more, int row, int button) { return button != B_NONE && (map[row] == button || more[row] == button); }
static void bt_drop(u8 *map, u8 *more, int row, int button)
{
    if (more[row] == button) more[row] = B_NONE;
    if (map[row] == button) { map[row] = more[row]; more[row] = B_NONE; }
}
static u8 *bt_usual(u8 *map, u8 *more, int row) { return map[row] < B_NONE ? &map[row] : more[row] < B_NONE ? &more[row] : 0; } /* where the first that every controller has is */
/* The first such button of a row becomes another one, or goes. The rest of the row stays. */
static void bt_swap(u8 *map, u8 *more, int row, int button)
{
    u8 *const at = bt_usual(map, more, row);
    if (button == B_NONE) { if (at) bt_drop(map, more, row, *at); return; }
    if (at) *at = (u8)button;
    else { if (map[row] != B_NONE) more[row] = map[row]; map[row] = (u8)button; }
}
static int bt_free(const u8 *map, const u8 *more, int row, int button) /* no other row on foot goes by it */
{
    for (int i = 0; i < BT_FOOT; i++) if (i != row && bt_has(map, more, i, button)) return 0; /* nor would, were its setting on */
    return 1;
}
/* Aiming down the sights is switched on or off: it takes the button of the grenades, those take that of changing them, and that goes to
 * the d-pad, or to where it was the last time; and back again. Whatever else the player has set stays, and so does a row's second button.
 * Without a button that would have to move, such as when only one on the back aims, nothing does. */
static void bt_suit_sights(int n)
{
    u8 *const m = g_bt.map[n], *const o = g_bt.more[n];
    if ((g_bt.aims[n] == 1) == g_bt.sights) return;
    const u8 *const aim = bt_usual(m, o, ON_AIM), *const grenade = bt_usual(m, o, ON_GRENADE), *const change = bt_usual(m, o, ON_SWITCH);
    const int a = aim ? *aim : B_NONE, g = grenade ? *grenade : B_NONE, c = change ? *change : B_NONE;
    g_bt.changed = 1;
    if (g_bt.sights) {
        const int stays = g_bt.aims[n] == 2 && m[ON_AIM] != B_NONE;
        g_bt.aims[n] = 1;
        if (stays || g == B_NONE) return;
        bt_swap(m, o, ON_GRENADE, c);
        bt_swap(m, o, ON_AIM, g);
        bt_swap(m, o, ON_SWITCH, B_NONE);
        const int to = g_bt.was[n] < B_NONE && bt_free(m, o, ON_SWITCH, g_bt.was[n]) ? g_bt.was[n] : bt_free(m, o, ON_SWITCH, B_LEFT) ? B_LEFT : B_NONE;
        if (m[ON_SWITCH] == B_NONE || (c != B_NONE && o[ON_SWITCH] == B_NONE && !bt_has(m, o, ON_SWITCH, to))) bt_swap(m, o, ON_SWITCH, to);
    } else {
        g_bt.aims[n] = 2;
        if (a == B_NONE) return;
        g_bt.aims[n] = 0;
        g_bt.was[n] = (u8)c;
        bt_swap(m, o, ON_AIM, B_NONE);
        if (g != B_NONE) bt_swap(m, o, ON_SWITCH, g);
        bt_swap(m, o, ON_GRENADE, a);
    }
}
static void bt_suit(int n)
{
    if (!g_bt.made[n]) return;
    bt_suit_sights(n);
    if (g_bt.runs[n] == g_bt.sprints) return;
    /* Sprinting is switched on, and its button has gone to something else meanwhile: it shares that of crouching, as the game's own layouts have it. */
    if (g_bt.sprints && !g_bt.runs[n] && g_bt.map[n][ON_SPRINT] == B_NONE) { g_bt.map[n][ON_SPRINT] = g_bt.map[n][ON_CROUCH]; g_bt.more[n][ON_SPRINT] = g_bt.more[n][ON_CROUCH]; }
    g_bt.runs[n] = (u8)g_bt.sprints;
    g_bt.changed = 1;
}
/* What layout `n`, 0 or 1, is until it is used for the first time: a copy of the one in use. */
static void bt_start(int n, const u8 *table)
{
    if (g_bt.made[n]) return;
    const int from = g_bt.layout && g_bt.layout - 1 != n ? g_bt.layout - 1 : -1;
    if (from < 0) bt_from(table, g_bt.map[n]);
    for (int i = 0; i < BT_ROWS; i++) { if (from >= 0) g_bt.map[n][i] = g_bt.map[from][i]; g_bt.more[n][i] = from >= 0 ? g_bt.more[from][i] : B_NONE; }
    g_bt.was[n] = from >= 0 ? g_bt.was[from] : B_NONE;
}
static u8 *bt_map(void) { return g_bt.map[g_bt.shown > BT_PRESETS]; }
static u8 *bt_more(void) { return g_bt.more[g_bt.shown > BT_PRESETS]; }
/* Whether the picture's words are ours: on the player's own layouts, and on the game's where this version moves things. */
static int bt_ours(void) { return g_bt.shown >= BT_PRESETS || g_bt.cars || g_bt.sights || g_bt.sprints; }
static const u8 *bt_view(void) /* the buttons of the layout in view, whichever it is */
{
    static u8 map[BT_ROWS];
    if (g_bt.shown >= BT_PRESETS) return bt_map();
    u8 table[28];
    bt_preset(g_bt.shown < 0 ? 0 : g_bt.shown, table); bt_from(table, map);
    return map;
}
static const u8 *bt_view_more(void)
{
    static const u8 none[BT_ROWS] = { [0 ... BT_ROWS - 1] = B_NONE };
    return g_bt.shown >= BT_PRESETS ? bt_more() : none;
}
/* A row gets one more button; with two, the one that it had first goes. Whatever else had it on that side, on foot or in vehicles, loses it; only sprint and crouch may share. */
static void bt_give(u8 *map, u8 *more, int row, int button)
{
    const int from = row < BT_FOOT ? 0 : BT_FOOT, to = row < BT_FOOT ? BT_FOOT : BT_ROWS;
    if (bt_has(map, more, row, button)) return;
    for (int i = from; i < to; i++) if (i != row && !((i == ON_SPRINT && row == ON_CROUCH) || (i == ON_CROUCH && row == ON_SPRINT))) bt_drop(map, more, i, button);
    if (map[row] == B_NONE) map[row] = (u8)button;
    else { if (more[row] != B_NONE) map[row] = more[row]; more[row] = (u8)button; }
}
static void bt_make(int n, const u8 *table) /* 0 or 1: it is the player's from now on, and kept */
{
    if (g_bt.made[n]) return;
    bt_start(n, table);
    g_bt.aims[n] = (u8)g_bt.sights; g_bt.runs[n] = (u8)g_bt.sprints;
    g_bt.made[n] = 1;
    g_bt.changed = 1;
}
static void bt_choose(int n, const u8 *table) /* 0 for one of the game's, else 1 or 2 */
{
    if (n) bt_make(n - 1, table);
    if (g_bt.layout == n) return;
    g_bt.layout = n;
    g_bt.changed = 1;
}
static void bt_show(int element, const u8 *table) /* which layout is in view */
{
    if (element >= BT_PRESETS) bt_start(element - BT_PRESETS, table);
    if (element == g_bt.shown) return;
    g_bt.shown = element; g_bt.editing = g_bt.waiting = 0; g_bt.row = 0; g_bt.sure = g_bt.missed = 0;
}
enum { BT_A, BT_B, BT_X, BT_Y, BT_PREVIOUS, BT_NEXT, BT_ACROSS, BT_OTHER };
/* Where a row is on the page: two columns, on foot and vehicles; the rows of settings that are off take no room. */
static int bt_side(int row) { return row >= BT_FOOT; }
static int bt_line(int row)
{
    int line = 0;
    for (int i = bt_side(row) ? BT_FOOT : 0; i < row; i++) line += bt_there(i);
    return line;
}
static int bt_row(int side, int line) /* the row there, or the last of that side */
{
    int found = side ? BT_FOOT : 0;
    for (int i = found; i < (side ? BT_ROWS : BT_FOOT) && line >= 0; i++) if (bt_there(i)) { found = i; line--; }
    return found;
}
/* 1: that was for the page of buttons, or for the picture. 0: the screen's own, which takes A for the layout in view (bt_choose) and B to leave. */
static int bt_event(int what, unsigned now_, const u8 *table)
{
    const int own = g_bt.shown >= BT_PRESETS;
    if (g_bt.waiting) return 1;
    if (!g_bt.editing) {
        if (what == BT_X) { g_bt.cars = !g_bt.cars; return 1; }
        if (what != BT_Y || !own) return 0;
        bt_make(g_bt.shown - BT_PRESETS, table);
        g_bt.editing = 1; g_bt.row = g_bt.cars ? BT_FOOT : 0; g_bt.sure = 0;
        return 1;
    }
    u8 *const map = bt_map();
    if (what != BT_Y) g_bt.sure = 0;
    g_bt.missed = 0;
    if (what == BT_A) { g_bt.waiting = 1; g_bt.armed = 0; g_bt.since = now_; }
    else if (what == BT_B) { g_bt.editing = 0; g_bt.cars = bt_side(g_bt.row); } /* the picture has what was being changed */
    else if (what == BT_X) { map[g_bt.row] = bt_more()[g_bt.row] = B_NONE; g_bt.changed = 1; }
    else if (what == BT_Y) {
        if (g_bt.sure && now_ - g_bt.sure < BT_SURE) { u8 usual[28]; bt_preset(0, usual); bt_from(usual, map); for (int i = 0; i < BT_ROWS; i++) bt_more()[i] = B_NONE; g_bt.changed = 1; g_bt.sure = 0; }
        else g_bt.sure = now_ ? now_ : 1;
    }
    else if (what == BT_ACROSS) g_bt.row = bt_row(!bt_side(g_bt.row), bt_line(g_bt.row));
    else if (what == BT_PREVIOUS || what == BT_NEXT) {
        const int from = bt_side(g_bt.row) ? BT_FOOT : 0, all = bt_side(g_bt.row) ? BT_ROWS - BT_FOOT : BT_FOOT;
        do g_bt.row = from + (g_bt.row - from + (what == BT_NEXT ? 1 : all - 1)) % all; while (!bt_there(g_bt.row));
    }
    return 1;
}
/* All the time: `down` is which buttons are held, `rear` which of the others. While a row waits, the first to be pressed is its own; those held already have to be let go first. */
static void bt_update(unsigned now_, unsigned down, unsigned long long rear)
{
    if (g_bt.missed && now_ - g_bt.missed >= BT_MISSED) g_bt.missed = 0;
    if (g_bt.sure && now_ - g_bt.sure >= BT_SURE) g_bt.sure = 0;
    if (!g_bt.waiting) return;
    if (g_bt.waiting == 2) { if (!down && !rear) g_bt.waiting = 0; return; } /* the press that did it is over: the menu may listen again */
    if (!down && !rear) g_bt.armed = 1;
    if (g_bt.armed && rear) {
        int which = 1;
        while (!(rear >> which & 1)) which++;
        bt_give(bt_map(), bt_more(), g_bt.row, B_REAR + which);
        g_bt.changed = 1; g_bt.waiting = 2;
        return;
    }
    if (g_bt.armed && down) {
        for (int b = 0; b < B_NONE; b++) if (down >> b & 1 && b != B_START && b != B_BACK) {
            bt_give(bt_map(), bt_more(), g_bt.row, b);
            g_bt.changed = 1; g_bt.waiting = 2;
            return;
        }
        if (down) { g_bt.waiting = 2; return; } /* Start or Back: they keep their jobs */
    }
    if (now_ - g_bt.since >= BT_WAIT) { if (!down && !rear) g_bt.missed = now_ ? now_ : 1; g_bt.waiting = down || rear ? 2 : 0; }
}
/* ---- what the screen says ---- */
static const char *const k_bt_name[B_NONE + 1] = { "LT", "RT", "D-pad Up", "D-pad Down", "D-pad Left", "D-pad Right", "Start", "Back", "L3", "R3", "A", "B", "X", "Y", "LB", "RB", "Not Defined" };
static const unsigned short k_bt_sign[B_NONE] = { 0xe106, 0xe107, 0xe108, 0xe109, 0xe10a, 0xe10b, 0xe10c, 0xe10d, 0xe10e, 0xe10f, 0xe100, 0xe101, 0xe102, 0xe103, 0xe104, 0xe105 };
static int bt_put(unsigned short *out, int at, const char *s) { while (*s && at < 250) out[at++] = (u8)*s++; out[at] = 0; return at; }
static int bt_put_number(unsigned short *out, int at, const char *s, int n) { at = bt_put(out, at, s); if (n > 9) out[at++] = (unsigned short)('0' + n / 10); out[at++] = (unsigned short)('0' + n % 10); out[at] = 0; return at; }
static int bt_put_rear(unsigned short *out, int at, int which)
{
    if (which < 3) return bt_put_number(out, at, g_bt.odin ? "M" : "Extra ", which);
    if (which < 19) return bt_put_number(out, at, "Button ", which - 2);
    if (which < 23) return bt_put_number(out, at, "Macro ", which - 18);
    if (which >= 27 && which < 31) return bt_put_number(out, at, "Paddle ", which - 26);
    return bt_put_number(out, at, which < 33 ? "Extra " : "Paddle ", which < 33 ? which - 20 : which - 32);
}
static int bt_put_button(unsigned short *out, int at, int button)
{
    if (button > B_REAR) return bt_put_rear(out, at, button - B_REAR);
    out[at++] = k_bt_sign[button];
    return bt_put(out, bt_put(out, at, " "), k_bt_name[button]);
}
/* The picture has 13 places for words: a button each, and one for the d-pad. */
static const u8 k_bt_places[13] = { B_LT, B_LB, B_START, B_BACK, B_L3, B_RT, B_RB, B_X, B_Y, B_B, B_A, B_R3, B_UP };
static int bt_place(const u8 *map, const u8 *more, int vehicle, int place, unsigned short *out)
{
    const int from = vehicle ? BT_FOOT : 0, to = vehicle ? BT_ROWS : BT_FOOT;
    int at = 0, have = 0;
    out[0] = 0;
    if (k_bt_places[place] == B_START) return bt_put(out, 0, "Game Menu");
    if (k_bt_places[place] == B_BACK) return bt_put(out, 0, "Multiplayer Score");
    if (k_bt_places[place] == B_UP) {
        for (int b = B_UP; b <= B_RIGHT; b++) for (int i = from; i < to; i++) if (bt_has(map, more, i, b) && bt_there(i)) {
            if (have++) at = bt_put(out, at, "  ");
            out[at++] = k_bt_sign[b]; at = bt_put(out, at, " "); at = bt_put(out, at, k_bt[i].label);
        }
        return at;
    }
    if (!vehicle && bt_has(map, more, ON_CROUCH, k_bt_places[place]) && bt_has(map, more, ON_SPRINT, k_bt_places[place]) && g_bt.sprints) return bt_put(out, 0, "Sprint / Crouch");
    for (int i = from; i < to; i++) if (bt_has(map, more, i, k_bt_places[place]) && bt_there(i)) { if (have++) at = bt_put(out, at, " / "); at = bt_put(out, at, k_bt[i].label); }
    return at;
}
static int bt_button(int row, unsigned short *out) /* the second half of a row */
{
    if (g_bt.waiting == 1 && row == g_bt.row) return bt_put(out, 0, "Press a button...");
    const int first = bt_map()[row], second = bt_more()[row];
    if (first == B_NONE) return bt_put(out, 0, k_bt_name[B_NONE]);
    int at = bt_put_button(out, 0, first);
    return second == B_NONE ? at : bt_put_button(out, bt_put(out, at, ", "), second);
}
static int bt_no_button(int row) { return bt_map()[row] == B_NONE; }
static int bt_undefined(int row) { return bt_no_button(row) && !(g_bt.waiting == 1 && row == g_bt.row); }
/* Under the picture: what has no button, of what the picture has. As many as there is room for. */
static int bt_missing(unsigned short *out)
{
    const int from = g_bt.cars ? BT_FOOT : 0, to = g_bt.cars ? BT_ROWS : BT_FOOT;
    int at = 0, left = 0;
    out[0] = 0;
    if (g_bt.shown < BT_PRESETS || g_bt.editing) return 0;
    for (int i = from; i < to; i++) left += bt_there(i) && bt_no_button(i);
    for (int i = from; i < to; i++) if (bt_there(i) && bt_no_button(i)) {
        if (at > 58) {
            at = bt_put(out, at, "  + ");
            if (left > 9) out[at++] = '1';
            out[at++] = (unsigned short)('0' + left % 10);
            return bt_put(out, at, " more");
        }
        if (at) at = bt_put(out, at, ", ");
        at = bt_put(out, at, k_bt[i].name);
        left--;
    }
    return at;
}
/* Under the title, what the others do: the picture has none of them. */
static int bt_rears(unsigned short *out)
{
    int at = 0;
    out[0] = 0;
    if (g_bt.shown < BT_PRESETS || g_bt.editing) return 0;
    for (int which = 1; which <= BT_REARS; which++) {
        int have = 0;
        for (int i = g_bt.cars ? BT_FOOT : 0; i < (g_bt.cars ? BT_ROWS : BT_FOOT) && at < 90; i++) if (bt_has(bt_map(), bt_more(), i, B_REAR + which) && bt_there(i)) {
            if (!have++) { if (at) at = bt_put(out, at, "    "); at = bt_put_rear(out, at, which); at = bt_put(out, at, ": "); } else at = bt_put(out, at, " / ");
            at = bt_put(out, at, k_bt[i].label);
        }
    }
    return at;
}
static int bt_say(unsigned short *out, int at, int button, const char *does) { out[at++] = k_bt_sign[button]; at = bt_put(out, at, " "); at = bt_put(out, at, does); return bt_put(out, at, "    "); }
static int bt_hint(unsigned short *out) /* the bottom line, in place of the game's Confirm and Cancel */
{
    int at = 0;
    out[0] = 0;
    if (!g_bt.editing) {
        at = bt_say(out, at, B_A, "Use This Layout"); at = bt_say(out, at, B_X, g_bt.cars ? "Show On Foot" : "Show Vehicles");
        if (g_bt.shown >= BT_PRESETS) at = bt_say(out, at, B_Y, "Change Buttons");
        return bt_say(out, at, B_B, "Back");
    }
    if (g_bt.sure) return bt_say(out, 0, B_Y, "Press again to reset every button");
    if (g_bt.waiting == 1) return bt_put(out, 0, "Press the button you want, on the front or the back (5 seconds)");
    if (g_bt.missed) return bt_put(out, 0, "No button came through. If you pressed one, your controller does not send it.");
    at = bt_say(out, at, B_A, "Change"); at = bt_say(out, at, B_X, "Clear"); at = bt_say(out, at, B_Y, "Reset All");
    return bt_say(out, at, B_B, "Back");
}
/* ---- the words added to the screen ----  one after another: two for each row, then these; the headings twice, a hair apart, which makes them bold */
enum { BT_HEAD_FOOT = 2 * BT_ROWS, BT_HEAD_CARS = BT_HEAD_FOOT + 2, BT_HEAD_NONE = BT_HEAD_CARS + 2, BT_NONE_LIST = BT_HEAD_NONE + 2, BT_REAR_LIST, BT_HINT, BT_WORDS };
enum { BT_WHITE, BT_BLUE, BT_RED };
static int bt_word(int which, unsigned short *out)
{
    out[0] = 0;
    if (which < 2 * BT_ROWS) return which & 1 ? bt_button(which >> 1, out) : bt_put(out, 0, k_bt[which >> 1].name);
    if (which >= BT_HINT) return bt_hint(out);
    if (which >= BT_REAR_LIST) return bt_rears(out);
    if (which >= BT_NONE_LIST) return bt_missing(out);
    return bt_put(out, 0, which < BT_HEAD_CARS ? "ON FOOT" : which < BT_HEAD_NONE ? "VEHICLES" : "NOT DEFINED:");
}
static int bt_word_seen(int which)
{
    unsigned short out[256];
    if (which == BT_HINT) return 1;
    if (which == BT_REAR_LIST) return bt_rears(out) != 0;
    if (which >= BT_HEAD_NONE) return bt_missing(out) != 0;
    return g_bt.editing && (which >= 2 * BT_ROWS || bt_there(which >> 1));
}
static int bt_word_color(int which)
{
    if (which >= 2 * BT_ROWS) return which == BT_NONE_LIST ? BT_RED : BT_WHITE;
    if (which & 1 && bt_undefined(which >> 1)) return BT_RED;
    return which >> 1 == g_bt.row ? BT_WHITE : BT_BLUE;
}
static int bt_row_top(int row) { return 178 + 26 * bt_line(row); } /* of the 640 the screen is high, as its other words have it */
static void bt_word_at(int which, float *left, float *top)
{
    if (which < 2 * BT_ROWS) { *left = (bt_side(which >> 1) ? 690.0f : 240.0f) + (which & 1 ? 172.0f : 0.0f); *top = (float)bt_row_top(which >> 1); return; }
    *left = which == BT_HINT ? 232.0f : which == BT_REAR_LIST ? 240.0f : which == BT_NONE_LIST ? 350.0f : which >= BT_HEAD_CARS && which < BT_HEAD_NONE ? 690.0f : 240.0f;
    *top = which == BT_HINT ? 552.0f : which == BT_REAR_LIST ? 172.0f : which >= BT_HEAD_NONE ? 512.0f : 148.0f;
    if (which >= 2 * BT_ROWS && which < BT_NONE_LIST && which & 1) *left += 0.7f;
}
/* How far the orange bar goes from where it is, behind the layout's name, to the row that is being changed. */
static void bt_bar(float *right, float *down)
{
    *right = !g_bt.editing ? 0.0f : bt_side(g_bt.row) ? -14.0f : -464.0f;
    *down = g_bt.editing ? (float)bt_row_top(g_bt.row) + 28.0f - 139.0f : 0.0f;
}
/* The words at the triggers and the d-pad stand over the ends of their lines, whatever their length: how far to the right they go. */
static float bt_aside(int place, int letters)
{
    const float half = 4.4f * (float)letters;
    return k_bt_places[place] == B_LT ? half - 76.0f : k_bt_places[place] == B_RT ? 86.0f - half : k_bt_places[place] == B_UP ? 58.0f - half : 0.0f;
}
/* ---- in play ----
 * The game's own table says which button each of its actions goes by. `base` is what it had there; `none` is a number that is no button. */
static void bt_table(const u8 *base, const u8 *map, int vehicle, int none, u8 *table)
{
    static const u8 foot[][2] = { { 8, ON_SHOOT }, { 7, ON_GRENADE }, { 1, ON_SWITCH }, { 3, ON_USE }, { 2, ON_SWAP }, { 5, ON_MELEE }, { 0, ON_JUMP }, { 6, ON_EQUIP }, { 13, ON_CROUCH }, { 14, ON_ZOOM }, { 17, ON_LIGHT }, { 26, ON_LIGHT } };
    static const u8 car[][2] = { { 8, IN_SHOOT }, { 9, IN_BOOST }, { 10, IN_SECOND }, { 0, IN_BRAKE }, { 13, IN_DOWN }, { 3, IN_USE }, { 14, IN_ZOOM }, { 17, IN_LIGHT }, { 26, IN_LIGHT } };
    for (int i = 0; i < 28; i++) table[i] = base[i];
    for (int i = 0; i < 12; i++) table[foot[i][0]] = map[foot[i][1]];
    table[9] = map[g_bt.sights ? ON_AIM : ON_GRENADE]; /* the left gun, of two, goes with the left hand's things */
    table[4] = map[g_bt.sights ? ON_GRENADE : ON_SWITCH];
    if (vehicle) for (int i = 0; i < 9; i++) table[car[i][0]] = map[car[i][1]];
    for (int i = 0; i < 28; i++) if (table[i] == B_NONE) table[i] = (u8)none;
}
/* ---- kept in a file ----  "buttons 2", the layout in use, and for each of the two "-" or: its aims, runs and was, then for each row its
 * first button and then for each its second, all as a sign from '0' on. The builds that were only tested had "buttons 1": "0" or "1" (aims), a
 * letter for each row and, if any row had one of the buttons on the back as well, a colon and for each row one of these: */
static const char k_bt_kept[BT_REARS + 2] = ".ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
enum { BT_KEPT = 10 + 1 + BT_LAYOUTS * (4 + 2 * BT_ROWS) + 1 };
static int bt_write(char *out)
{
    int at = 0;
    for (const char *s = "buttons 2 "; *s; s++) out[at++] = *s;
    out[at++] = (char)('0' + g_bt.layout);
    for (int n = 0; n < BT_LAYOUTS; n++) {
        out[at++] = ' ';
        if (!g_bt.made[n]) { out[at++] = '-'; continue; }
        out[at++] = (char)('0' + g_bt.aims[n]); out[at++] = (char)('0' + g_bt.runs[n]); out[at++] = (char)('0' + g_bt.was[n]);
        for (int i = 0; i < 2 * BT_ROWS; i++) out[at++] = (char)('0' + (i < BT_ROWS ? g_bt.map[n][i] : g_bt.more[n][i - BT_ROWS]));
    }
    out[at++] = '\n';
    return at;
}
static int bt_can(int button) { return button >= 0 && button <= B_REAR + BT_REARS && button != B_START && button != B_BACK; }
static int bt_read(const char *in, int size) /* 0: not one of ours, and nothing is changed */
{
    const char *const head = "buttons ";
    int at = 0, layout;
    u8 made[BT_LAYOUTS] = { 0 }, aims[BT_LAYOUTS] = { 0 }, runs[BT_LAYOUTS] = { 0 }, was[BT_LAYOUTS] = { 0 }, map[BT_LAYOUTS][BT_ROWS], more[BT_LAYOUTS][BT_ROWS];
    for (; head[at]; at++) if (at >= size || in[at] != head[at]) return 0;
    if (at + 2 >= size || (in[at] != '1' && in[at] != '2') || in[at + 1] != ' ') return 0;
    const int old = in[at] == '1';
    at += 2;
    if (in[at] < '0' || in[at] > '0' + BT_LAYOUTS) return 0;
    layout = in[at++] - '0';
    for (int n = 0; n < BT_LAYOUTS; n++) {
        if (at + 1 >= size || in[at++] != ' ') return 0;
        if (in[at] == '-') { at++; continue; }
        made[n] = 1;
        if (!old) {
            if (at + 3 + 2 * BT_ROWS > size || in[at] < '0' || in[at] > '2' || in[at + 1] < '0' || in[at + 1] > '2' || !bt_can(in[at + 2] - '0')) return 0;
            aims[n] = (u8)(in[at] - '0'); runs[n] = (u8)(in[at + 1] - '0'); was[n] = (u8)(in[at + 2] - '0');
            at += 3;
            for (int i = 0; i < 2 * BT_ROWS; i++, at++) {
                if (!bt_can(in[at] - '0')) return 0;
                (i < BT_ROWS ? map[n] : more[n])[i % BT_ROWS] = (u8)(in[at] - '0');
            }
            for (int i = 0; i < BT_ROWS; i++) if (map[n][i] == more[n][i] ? map[n][i] != B_NONE : map[n][i] == B_NONE) return 0;
            continue;
        }
        if (at + 1 + BT_ROWS > size || (in[at] != '0' && in[at] != '1')) return 0;
        aims[n] = (u8)(in[at++] - '0'); runs[n] = 2; was[n] = B_NONE;
        for (int i = 0; i < BT_ROWS; i++, at++) {
            if (in[at] > 'a' + B_NONE || !bt_can(in[at] - 'a')) return 0;
            map[n][i] = (u8)(in[at] - 'a'); more[n][i] = B_NONE;
        }
        if (at < size && in[at] == ':' && at + BT_ROWS >= size) return 0;
        if (at < size && in[at] == ':') for (int i = (at++, 0); i < BT_ROWS; i++, at++) {
            int which = 0;
            while (which <= BT_REARS && k_bt_kept[which] != in[at]) which++;
            if (which > BT_REARS) return 0;
            if (which) *(map[n][i] == B_NONE ? &map[n][i] : &more[n][i]) = (u8)(B_REAR + which);
        }
    }
    if (layout && !made[layout - 1]) return 0;
    g_bt.layout = layout;
    for (int n = 0; n < BT_LAYOUTS; n++) if ((g_bt.made[n] = made[n])) {
        g_bt.aims[n] = aims[n]; g_bt.runs[n] = runs[n]; g_bt.was[n] = was[n];
        for (int i = 0; i < BT_ROWS; i++) { g_bt.map[n][i] = map[n][i]; g_bt.more[n][i] = more[n][i]; }
    }
    return 1;
}
