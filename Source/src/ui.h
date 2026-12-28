#include "art.h"
static GLuint uiTexture, uiLight;
static float mx = -1, my = -1;
static bool click, mouseMoved;
static int action, focus, previousMenu = -1;
static int savedFocus[8] = {0, 11, 26, 1, 28, 52, 38, 4};
static int slotReturn = 1;
enum { CRT_FIRST = 71, CRT_OFF = CRT_FIRST + COUNT(crtNames) };
static int displayFocus(void) { return crt ? CRT_FIRST + crtStyle : CRT_OFF; }

static unsigned heldPad;
static bool confirmExit;
static const int cards[] = {2, 3, 6, 5, 56};
typedef struct {
    int x, y, w, h, id;
} Choice;
static Choice choices[32];
static int nChoices;
static bool initMenu(void) {
    uiLight = texture(GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 160, 120, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    uiTexture = texture(GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 320, 240, 0, GL_BGRA, GL_UNSIGNED_BYTE, NULL);
    return uiTexture && uiLight;
}
static void zone(int x, int y, int w, int h, int id) {
    if (nChoices < COUNT(choices))
        choices[nChoices++] = (Choice){x, y, w, h, id};
}
static int indexOf(int id) {
    for (int i = 0; i < nChoices; i++)
        if (choices[i].id == id)
            return i;
    return -1;
}
static void menuLayout(void) {
    nChoices = 0;
    if (confirmExit) {
        zone(67, 130, 86, 19, 57);
        zone(166, 130, 86, 19, 58);
    } else if (menu == 1) {
        if (playing) {
            zone(124, 71, 72, 17, 4);
            zone(124, 93, 72, 17, 7);
        }
        zone(14, 54, 109, 89, 11);
        zone(197, 54, 109, 89, 12);
        for (int i = 0; i < COUNT(cards); i++)
            zone(5 + i * 63, 154, 58, 46, cards[i]);
        for (int i = 0; i < 12; i++)
            zone(2 + 80 * (i / 3), 208 + 10 * (i % 3), 77, 10, 100 + i);
    } else if (menu == 7) {
        const int ids[] = {4, 52, 53, 7, 8, 9, 1, 56};
        for (int i = 0; i < COUNT(ids); i++)
            zone(83, 55 + i * 19, 154, 17, ids[i]);
    } else if (menu == 2) {
        zone(23, 59, 65, 18, CRT_FIRST);
        zone(91, 59, 53, 18, CRT_FIRST + 1);
        zone(147, 59, 59, 18, CRT_FIRST + 2);
        zone(209, 59, 53, 18, CRT_FIRST + 3);
        zone(265, 59, 32, 18, CRT_OFF);
        for (int j = 0; j < 3; j++) {
            zone(115, 94 + j * 22, 19, 17, 30 + 2 * j);
            zone(268, 94 + j * 22, 19, 17, 31 + 2 * j);
        }
        zone(31, 161, 126, 18, 36);
        zone(163, 161, 126, 18, 9);
    } else if (menu == 3) {
        for (int i = 0; i < 2; i++)
            if (pads[i].js) {
                zone(177, 62 + 55 * i, 61, 17, 40 + i);
                zone(242, 62 + 55 * i, 53, 17, 42 + i);
            }
    } else if (menu == 4) {
        zone(30, 60, 90, 18, 28);
        zone(125, 60, 165, 18, 29);
        if (!accuracy)
            for (int i = 0; i < 3; i++)
                zone(27 + 90 * i, 96, 86, 17, 20 + i);
        zone(134, 137, 77, 17, 24);
        zone(216, 137, 77, 17, 25);
        zone(28, 172, 124, 18, 39);
        zone(158, 172, 134, 18, 37);
    }
    if (menu == 5) {
        if (previousMenu != 5 || refreshTiles)
            scanSlots();
        for (int i = 0; i < 10; i++)
            zone(26 + (i % 5) * 54, 72 + (i / 5) * 42, 50, 39, 61 + i);
        zone(27, 173, 84, 17, 52);
        zone(118, 173, 84, 17, 53);
        zone(209, 173, 84, 17, 54);
    }
    if (menu == 6)
        zone(109, 196, 102, 18, 38);
    else if (menu == 4) {
        zone(28, 196, 124, 18, 55);
        zone(158, 196, 134, 18, 1);
    } else if (menu > 1 && menu != 7 && !confirmExit)
        zone(109, 196, 102, 18, 1);
    if (menu != previousMenu) {
        if (previousMenu > 0 && previousMenu <= 7)
            savedFocus[previousMenu] = focus;
        focus = menu ? savedFocus[menu] : 0;
        if (menu == 1 && playing && previousMenu <= 0)
            focus = 4;
        if (menu == 2)
            focus = displayFocus();
        if (menu == 4)
            focus = previousMenu == 6 ? 37 : (accuracy ? 29 : 28);
        if (menu == 7)
            focus = recording ? 8 : 4;
        if (menu == 5)
            focus = 60 + slot;
        previousMenu = menu;
    }
    if (nChoices && indexOf(focus) < 0)
        focus = choices[0].id;
    if ((mouseMoved || click) && binding < 0)
        for (int j = 0; j < nChoices; j++) {
            Choice b = choices[j];
            if (mx >= b.x && mx < b.x + b.w && my >= b.y && my < b.y + b.h) {
                if (menu == 5 && b.id >= 61 && !click)
                    continue;
                focus = b.id;
                if (menu == 5 && b.id >= 61)
                    chooseTile(b.id - 60);
                if (click)
                    action = focus;
            }
        }
    mouseMoved = false;
    click = false;
}
static void nav(int key) {
    if (!menu || binding >= 0 || action)
        return;
    menuLayout();
    int idx = indexOf(focus);
    if (idx < 0)
        return;
    if (key == START || key == BTN_B) {
        action = focus;
        return;
    }
    if (confirmExit) {
        if (key == BTN_C)
            action = 57;
        else
            focus = focus == 57 ? 58 : 57;
        return;
    }
    if (key == BTN_C) {
        if (menu == 7)
            action = 4;
        else if (menu > 1)
            action = menu == 6 ? 38 : 1;
        else if (playing)
            action = 4;
        return;
    }
    if (menu == 1 && focus == 4 && key == DOWN) {
        focus = systemId ? 12 : 11;
        return;
    }
    if (menu == 7 && (key == UP || key == DOWN)) {
        focus = choices[(idx + nChoices + (key == UP ? -1 : 1)) % nChoices].id;
        return;
    }
    if (menu == 7 && (key == LEFT || key == RIGHT)) {
        selectSlot(key == LEFT ? -1 : 1);
        return;
    }
    if (menu == 5 && focus >= 61 && (key == LEFT || key == RIGHT)) {
        selectSlot(key == LEFT ? -1 : 1);
        focus = 60 + slot;
        return;
    }
    if (menu == 1 && playing && (focus == 11 || focus == 12) && key == UP) {
        focus = 4;
        return;
    }
    if (menu == 1 && playing && focus == 4 && key == RIGHT) {
        focus = 7;
        return;
    }
    if (menu == 1 && playing && focus == 7 && key == LEFT) {
        focus = 4;
        return;
    }
    if (menu == 1 && (focus == 11 || focus == 12) && (key == LEFT || key == RIGHT)) {
        focus = 23 - focus;
        return;
    }
    if (menu == 1 && (focus == 11 || focus == 12) && key == DOWN) {
        focus = focus == 11 ? 2 : 6;
        return;
    }
    Choice a = choices[idx];
    int x = a.x + a.w / 2, y = a.y + a.h / 2, best = 99999, pick = focus;
    bool horizontal = key == LEFT || key == RIGHT;
    for (int i = 0; i < nChoices; i++) {
        Choice b = choices[i];
        int dx = b.x + b.w / 2 - x, dy = b.y + b.h / 2 - y;
        int advance = horizontal ? dx : dy, side = abs(horizontal ? dy : dx);
        if (key == LEFT || key == UP)
            advance = -advance;
        if (horizontal && side > 2)
            continue;
        if (advance <= 0)
            advance += horizontal ? 320 : 240;
        int cost = advance * 6 + side;
        if (cost < best) {
            best = cost;
            pick = b.id;
        }
    }
    focus = pick;
    if (menu == 5 && focus >= 61)
        chooseTile(focus - 60);
}
static void gamepadMenu(void) {
    unsigned pressed = 0;
    for (int k = 0; k < NKEYS; k++)
        if (button(&pads[0], k))
            pressed |= 1u << k;
    unsigned fresh = pressed & ~heldPad;
    heldPad = pressed;
    if (!menu || binding >= 0)
        return;
    for (int k = 0; k < 4; k++)
        if (fresh & (1u << k)) {
            nav(k);
            return;
        }
    if (fresh & (1u << START))
        nav(START);
    else if (menu != 3 && fresh & (1u << BTN_B))
        nav(BTN_B);
    else if (menu != 3 && fresh & (1u << BTN_C))
        nav(BTN_C);
}
static void option(int id, const char *s, bool active) {
    int i = indexOf(id);
    if (i < 0)
        return;
    Choice b = choices[i];
    bool hot = focus == id && binding < 0;
    frameBox(b.x, b.y, b.w, b.h, hot);
    if (id >= CRT_FIRST && id <= CRT_OFF) {
        if (active) {
            cut(b.x + 3, b.y + 3, b.w - 6, b.h - 6, 2, 0x13417d);
            box(b.x + 7, b.y + b.h - 4, b.w - 14, 1, 0x46edff);
        }
        label(b.x + b.w / 2, b.y + 5, s, active ? ice : white);
        return;
    }
    if (active) {
        cut(b.x + 3, b.y + 3, b.w - 6, b.h - 6, 1, 0x263581);
        if (b.w > 50)
            gem(b.x + 8, b.y + b.h / 2, 4);
    }
    label(b.x + b.w / 2 + (active ? 3 : 0), b.y + (b.h - 7) / 2, s, hot ? chrome[7] : active ? ice : white);
}
static void logo(void) {
    wing(48, 16, -1);
    wing(272, 16, 1);
    metal(160, 6, "eX-dR1VE", 4, 7, chrome);
    sparkle(85, 6, 19);
    sparkle(206, 7, 67);
}
static void media(int cx, int id) {
    bool hot = focus == id;
    int bob = hot ? (int)round(1.5 * sin(tick * .12)) : 0;
    oval(cx, 118, 42, 4, 0x100c3d);
    oval(cx, 117, 39, 3, hot ? neon[3] : blue[4]);
    oval(cx, 117, 36, 2, dark);
    if (id == 11)
        cartridge(cx, 86 + bob);
    else
        compactDisc(cx, 84 + bob);
    cut(cx - 57, 120, 114, 23, 4, dark);
    cut(cx - 56, 121, 112, 21, 4, hot ? neon[5] : blue[5]);
    cut(cx - 55, 122, 110, 19, 4, hot ? 0x0a8bcc : 0x112749);
    cut(cx - 53, 123, 106, 17, 3, hot ? 0x0b345d : 0x081329);
    metal(cx, 124, id == 11 ? "GENESIS" : "SATURN", 2, 2, hot ? chrome : blue);
    if (hot) {
        int p = (tick / 7) % 3;
        arrow(cx - 66 + p, 131, 1);
        arrow(cx + 65 - p, 131, -1);
    }
}
/* Compact, hand-drawn 3x5 legends. Each octal digit is one scanline.
   M and W use a wider cell. */
static void tiny(int x, int y, const char *s, RGB color) {
    static const unsigned font[128] = {
        ['A'] = 025755, ['B'] = 065656, ['C'] = 034443, ['D'] = 065556, ['E'] = 074647, ['F'] = 074644,
        ['G'] = 034553, ['H'] = 055755, ['I'] = 072227, ['J'] = 071152, ['K'] = 055655, ['L'] = 044447,
        ['N'] = 057775, ['O'] = 025552, ['P'] = 065644, ['Q'] = 025573, ['R'] = 065655, ['S'] = 034216,
        ['T'] = 072222, ['U'] = 055557, ['V'] = 055552, ['X'] = 055255, ['Y'] = 055222, ['Z'] = 071247,
        ['/'] = 011244, ['0'] = 075557, ['1'] = 026227, ['2'] = 071747, ['3'] = 071717, ['4'] = 055711,
        ['5'] = 074717, ['6'] = 074757, ['7'] = 071222, ['8'] = 075757, ['9'] = 075717,
    };
    for (; *s; s++) {
        if (*s == 'N') {
            const int shape[] = {17, 25, 21, 19, 17};
            for (int j = 0; j < 5; j++)
                for (int i = 0; i < 5; i++)
                    if (shape[j] & (16 >> i))
                        dot(x + i, y + j, color);
            x += 6;
        } else if (*s == 'M' || *s == 'W') {
            const int wide[] = {17, 27, 21, 17, 17};
            for (int j = 0; j < 5; j++)
                for (int i = 0; i < 5; i++)
                    if (wide[*s == 'M' ? j : 4 - j] & (16 >> i))
                        dot(x + i, y + j, color);
            x += 6;
        } else {
            unsigned bits = font[(unsigned char)*s];
            for (int j = 0; j < 5; j++)
                for (int i = 0; i < 3; i++)
                    if (bits & (1u << (14 - 3 * j - i)))
                        dot(x + i, y + j, color);
            x += 4;
        }
    }
}
static void shortcutBar(void) {
    box(0, 206, 320, 34, 0x040d21);
    box(0, 206, 320, 1, 0x375982);
    for (int j = 1; j <= 3; j++)
        box(80 * j, 209, 1, 28, 0x1b3556);
    const char *keys[] = {"MENU/RESUME",
                          "CONTROLS",
                          "TOGGLE CRT",
                          "DISPLAY",
                          recording ? "STOP CAPTURE" : "RECORD VIDEO",
                          "SAVE STATE",
                          "NEXT SLOT",
                          "LOAD STATE",
                          "SAVE SLOTS",
                          "DIAGNOSTICS",
                          fullscreen ? "WINDOW MODE" : "FULLSCREEN",
                          "OPEN GAME"};
    for (int i = 0; i < 12; i++) {
        int x = 5 + (i / 3) * 80, y = 209 + (i % 3) * 10;
        bool hot = focus == 100 + i;
        char key[5];
        snprintf(key, sizeof key, "F%d", i + 1);
        if (hot)
            cut(x - 2, y - 1, 75, 10, 2, 0x124778);
        cut(x, y, 17, 8, 1, hot ? ice : 0x1a395f);
        box(x + 1, y + 7, 15, 1, hot ? neon[4] : 0x315576);
        tiny(x + (i > 8 ? 3 : 5), y + 1, key, hot ? dark : 0x9cebff);
        tiny(x + 21, y + 1, keys[i], hot ? white : i == 4 && recording ? 0xff7c91 : 0xc0d7f0);
    }
}

static void mainPage(void) {
    logo();
    media(80, 11);
    media(240, 12);
    if (playing) {
        option(4, "RESUME", false);
        option(7, "STATES", false);
    }
    // Reserve the gap between the console names and the command row.
    bool connected = padNotice && notice[0] && SDL_GetTicks64() < expires;
    int cx = connected ? 237 : 160;
    cut(cx - 49, 143, 98, 11, 3, dark);
    cut(cx - 46, 144, 23, 9, 2, 0x235785);
    word(cx - 43, 145, "ESC", ice);
    word(cx - 16, 145, "GAME MENU", white);
    if (connected) {
        cut(10, 143, 153, 11, 3, dark);
        label(86, 145, notice, ice);
    }
    const char *titles[] = {"DISPLAY", "CONTROLS", "SYSTEM", "CAPTURES", "EXIT"};
    for (int i = 0; i < COUNT(cards); i++) {
        int x = 34 + i * 63, y = 172;
        bool hot = focus == cards[i];
        if (hot)
            frameBox(x - 29, 154, 58, 46, true);
        else
            cut(x - 29, 154, 58, 46, 5, 0x07152e);
        if (i == 0)
            monitorIcon(x, y);
        if (i == 1)
            padIcon(x, y);
        if (i == 2)
            gearIcon(x, y);
        if (i == 3)
            cameraIcon(x, y);
        if (i == 4) {
            RGB bg = hot ? 0x183572 : 0x07152e;
            oval(x, y + 2, 13, 13, dark);
            oval(x, y, 13, 13, chrome[2]);
            oval(x, y - 1, 12, 12, chrome[7]);
            oval(x, y, 11, 11, chrome[4]);
            oval(x, y, 9, 9, chrome[2]);
            oval(x, y, 8, 8, bg);
            box(x - 5, y - 14, 11, 11, bg);
            box(x - 2, y - 14, 5, 16, 0xbd3155);
            box(x - 2, y - 14, 4, 14, 0xff6174);
            box(x - 1, y - 14, 2, 12, 0xffefef);
        }
        label(x, 189, titles[i], hot ? chrome[7] : white);
        if (hot)
            sparkle(x + 15, y - 11, 4);
    }
    shortcutBar();
}
static void pausePage(void) {
    for (int y = 0; y < 240; y++)
        for (int x = 0; x < 320; x++)
            screen[y][x] = 0x60020b1d;
    frameBox(74, 14, 172, 212, false);
    metal(160, 23, "PAUSED", 2, 3, chrome);
    gem(94, 30, 5);
    gem(226, 30, 5);
    char info[48];
    if (strlen(slotInfo) == 20 && slotInfo[4] == '-')
        snprintf(info, sizeof info, "SLOT %02d   %.8s %.5s", slot, slotInfo + 2, slotInfo + 12);
    else
        snprintf(info, sizeof info, "SLOT %02d   %.16s", slot,
                 strlen(slotInfo) > 16 ? "CHECK VERSION" : slotInfo);
    label(160, 45, info, ice);
    option(4, "RESUME            ESC", false);
    option(52, "SAVE STATE         F6", false);
    option(53, "LOAD STATE         F8", false);
    option(7, "SAVE SLOTS         F9", false);
    option(8, recording ? "STOP CAPTURE       F5" : "CAPTURE VIDEO      F5", false);
    option(9, fullscreen ? "WINDOW MODE       F11" : "FULLSCREEN        F11", false);
    option(1, "MAIN MENU          F1", false);
    option(56, "EXIT PROGRAM", false);
    if (recording)
        oval(90, 139, 2, 2, 0xff3952);
    label(160, 211, recording ? "RECORDING PAUSED" : "LEFT / RIGHT   SLOT", recording ? chrome[6] : sky);
}

static void submenu(void) {
    frameBox(15, 9, 290, 210, false);
    for (int i = 0; i < 2; i++) {
        int x = i ? 300 : 19;
        gem(x, 14, 6);
        gem(x, 213, 6);
    }
    box(28, 53, 264, 1, chrome[3]);
    box(36, 52, 248, 1, chrome[6]);
    gem(160, 53, 5);
    if (menu == 2) {
        monitorIcon(51, 32);
        metal(176, 20, "DISPLAY", 3, 4, chrome);
        for (int i = 0; i < COUNT(crtNames); i++)
            option(CRT_FIRST + i, crtNames[i], crt && crtStyle == i);
        option(CRT_OFF, "OFF", !crt);
        const char *styles[] = {"SONY PVM  /  CLASSIC RGB",
                                "ARCADE  /  BOLD SLOT MASK",
                                "HOME TV  /  WARM COMPOSITE",
                                "STUDIO  /  FINE GRILLE"};
        label(160, 81, crt ? styles[crtStyle] : "ORIGINAL PIXELS", ice);
        int vals[] = {lines, split, glow};
        const char *labs[] = {"SCANLINES", "RGB SPLIT", "BLOOM"};
        for (int i = 0; i < 3; i++) {
            int y = 94 + 22 * i;
            char pct[12];
            snprintf(pct, sizeof pct, "%3d%%", vals[i]);
            word(32, y + 5, labs[i], white);
            word(89, y + 5, pct, ice);
            option(30 + i * 2, "-", false);
            option(31 + i * 2, "+", false);
            box(138, y + 3, 126, 11, dark);
            for (int k = 0; k < 20; k++) {
                int x = 141 + 6 * k;
                bool on = vals[i] > k * 5;
                box(x, y + 5, 5, 7, on ? chrome[3] : blue[2]);
                box(x, y + 5, 5, 4, on ? chrome[5] : blue[3]);
                box(x, y + 5, 5, 1, on ? chrome[7] : blue[4]);
            }
        }
        option(36, "RESTORE DEFAULTS", false);
        option(9, fullscreen ? "WINDOW MODE F11" : "FULLSCREEN F11", false);
        label(160, 184, "F3  TOGGLE    SHIFT F3  NEXT CRT", sky);
    } else if (menu == 3) {
        padIcon(50, 32);
        metal(178, 20, "CONTROLS", 3, 4, chrome);
        for (int i = 0; i < 2; i++) {
            int y = 62 + 55 * i;
            char s[48];
            const char *name = pads[i].js ? SDL_JoystickName(pads[i].js) : i ? "NO PAD" : "KEYBOARD";
            snprintf(s, sizeof s, "P%d  %.20s", i + 1, name ? name : "PAD");
            word(26, y + 5, s, chrome[6]);
            option(40 + i, "REMAP", false);
            option(42 + i, "RESET", false);
            const char *cap[] = {"U", "D", "L", "R", "A", "B", "C", "X", "Y", "Z", "L", "R", "ST", "M"};
            for (int k = 0; k < NKEYS; k++) {
                int x = 28 + 19 * k;
                bool on = keys[i][k];
                cut(x, y + 22, 17, 16, 2, on ? chrome[6] : blue[3]);
                cut(x + 1, y + 23, 15, 14, 2, on ? chrome[3] : blue[1]);
                label(x + 9, y + 26, cap[k], on ? white : k < 4 ? ice : sky);
            }
            box(27, y + 45, 266, 1, blue[3]);
        }
        if (binding >= 0) {
            char msg[72];
            snprintf(msg, sizeof msg, "PAD %d   PRESS %s   %d/%d", whichPad + 1, labels[binding], binding + 1,
                     NKEYS);
            if (waitingForRelease)
                snprintf(msg, sizeof msg, "PAD %d   RELEASE CONTROLS TO CONTINUE", whichPad + 1);
            label(160, 170, msg, chrome[6]);
            label(160, 183, "SPACE  SKIP    ESC  CANCEL", ice);
        } else {
            label(160, 170, "ABC  Z X C    XYZ  A S D    L/R  Q E", white);
            label(160, 183, "START  ENTER    MODE  RIGHT SHIFT", sky);
        }
    } else if (menu == 5) {
        cut(34, 17, 32, 31, 3, chrome[2]);
        cut(34, 16, 31, 30, 3, chrome[6]);
        box(41, 16, 17, 11, dark);
        box(51, 17, 5, 9, chrome[4]);
        box(39, 31, 21, 15, chrome[3]);
        box(40, 32, 19, 14, white);
        for (int i = 0; i < 3; i++)
            box(43, 35 + i * 3, 13, 1, blue[3]);
        metal(181, 20, "SAVE STATES", 3, 3, chrome);
        char caption[80];
        snprintf(caption, sizeof caption, "%.28s   /   %s", base(game),
                 sessionOnly  ? "SESSION"
                 : strictLive ? "ACCURACY"
                              : "STANDARD");
        label(160, 60, caption, white);
        for (int i = 1; i <= 10; i++) {
            int x = 26 + ((i - 1) % 5) * 54, y = 72 + ((i - 1) / 5) * 42;
            frameBox(x, y, 50, 39, i == slot);
            if (tiles[i].filled) {
                for (int j = 0; j < 33; j++)
                    memcpy(&screen[y + 3 + j][x + 3], tiles[i].picture[j], 44 * sizeof(RGB));
            } else
                label(x + 25, y + 21, !strcmp(tiles[i].info, "EMPTY") ? "EMPTY" : "CHECK", sky);
            box(x + 3, y + 3, 15, 10, i == slot ? neon[5] : blue[2]);
            snprintf(caption, sizeof caption, "%02d", i);
            word(x + 5, y + 4, caption, i == slot ? dark : white);
            if (focus == 60 + i)
                gem(x + 42, y + 7, 4);
        }
        snprintf(caption, sizeof caption, "SLOT %02d    %s", slot, slotInfo);
        label(160, 160, caption, ice);
        option(52, "SAVE F6", false);
        option(53, "LOAD F8", false);
        option(54, "FOLDER", false);
    } else if (menu == 6) {
        gearIcon(45, 32);
        metal(181, 20, "DIAGNOSTICS", 3, 3, chrome);
        char info[112];
        if (playing) {
            snprintf(info, sizeof info, "%s  /  %s", names[systemId],
                     strictLive ? "HARDWARE ACCURACY" : "STANDARD");
            label(160, 63, info, chrome[6]);
            snprintf(info, sizeof info, "%s   %.4f HZ   %d X %d", region == RETRO_REGION_PAL ? "PAL" : "NTSC",
                     fps, frameW, frameH);
            label(160, 81, info, white);
            if (workBytes)
                snprintf(info, sizeof info, "WORK RAM  %zu KIB     AUDIO  %d HZ", workBytes / 1024, rate);
            else
                snprintf(info, sizeof info, "WORK RAM  UNREPORTED    AUDIO  %d HZ", rate);
            label(160, 96, info, ice);
            if (meter.speed > 0)
                snprintf(info, sizeof info, "LAST SECOND   %.2f FPS   %.1f%% SPEED", meter.speed,
                         100 * meter.speed / fps);
            else
                copystr(info, "PLAY FOR ONE SECOND TO MEASURE SPEED");
            label(160, 111, info, sky);
            box(32, 125, 256, 1, blue[3]);
            if (strictLive) {
                label(160, 136,
                      systemId ? "SH2 FULL CACHE  /  EXACT INTERLEAVE"
                               : "M68K 100%   /   BUS LOCKUPS ENABLED",
                      chrome[7]);
                label(160, 150,
                      systemId ? "JIT OFF   /   NO EXPANSION CART" : "SPRITE LIMIT ON   /   NUKED YM2612",
                      white);
                label(160, 164,
                      systemId ? "VERIFIED BIOS   /   VDP1 MESH" : "ADDRESS ERRORS ON   /   DOUBLE FIELD",
                      ice);
            } else {
                label(160, 136,
                      systemId == 2 ? "EMULATED BIOS  /  LIMITED COMPATIBILITY" : "STANDARD PROFILE", white);
                label(160, 151, "HARDWARE CHECKS ARE OFF", chrome[6]);
                label(160, 165, "USE SYSTEM TO CHANGE THE NEXT BOOT", ice);
            }
            label(160, 181,
                  strictLive != accuracy ? "PROFILE CHANGE PENDING  /  REOPEN GAME"
                                         : "EMULATION PAUSED WHILE MENU IS OPEN",
                  sky);
        } else {
            label(160, 65, accuracy ? "NEXT BOOT  /  HARDWARE ACCURACY" : "NEXT BOOT  /  STANDARD", ice);
            label(160, 86, "GENESIS  /  HARDWARE ACCURACY", chrome[6]);
            label(160, 100, "STOCK CLOCKS   SPRITE LIMIT   BUS LOCKUPS", white);
            label(160, 121, "SATURN  /  HARDWARE ACCURACY", chrome[6]);
            label(160, 135, "BEETLE ONLY   REAL BIOS   NO RAM CART", white);
            snprintf(info, sizeof info, "BIOS  US/EU %s   JP %s", biosLabel[biosState[0]],
                     biosLabel[biosState[1]]);
            label(160, 151, info, ice);
            label(160, 178, "OPEN A GAME FOR TIMING AND RAM DETAILS", sky);
        }
        option(38, "SYSTEM", false);
        return;
    } else {
        gearIcon(50, 32);
        metal(175, 20, "SYSTEM", 3, 4, chrome);
        option(28, "STANDARD", !accuracy);
        option(29, "HARDWARE ACCURACY", accuracy);
        if (accuracy) {
            label(160, 85, "GENESIS   NO BIOS NEEDED", white);
            label(160, 102, "SATURN   BEETLE / ORIGINAL BIOS", chrome[6]);
        } else {
            label(160, 84, "SATURN CORE", chrome[6]);
            option(20, "AUTO", !preferred);
            option(21, "BEETLE", preferred == 1);
            option(22, "YABAUSE", preferred == 2);
        }
        char status[96];
        snprintf(status, sizeof status, "BIOS   US/EU %s    JP %s", biosLabel[biosState[0]],
                 biosLabel[biosState[1]]);
        label(160, 120, status, ice);
        word(30, 142, "GENESIS PAD", chrome[6]);
        option(24, "3 BUTTON", buttons == 3);
        option(25, "6 BUTTON", buttons == 6);
        label(160, 159,
              playing && accuracy != strictLive ? "REOPEN GAME TO CHANGE PROFILE"
              : playing        ? (strictLive ? "ACTIVE  /  HARDWARE ACCURACY" : "ACTIVE  /  STANDARD")
              : accuracy       ? "NO YABAUSE FALLBACK   /   NO RAM CART"
              : preferred == 2 ? "EMULATED BIOS  /  REDUCED COMPATIBILITY"
              : preferred == 1 ? "MATCHING BIOS REQUIRED"
                               : "BEETLE FIRST  /  YABAUSE FALLBACK",
              sky);
        option(39, "IMPORT BIOS", false);
        option(37, "DIAGNOSTICS  F10", false);
        option(55, "DESKTOP LINK", false);
    }
    option(1, "BACK", false);
}
static void footer(void) {
    box(0, 222, 320, 18, dark);
    box(0, 222, 320, 1, blue[4]);
    const char *msg = "D-PAD  MOVE    START  SELECT    ESC  BACK";

    if (menu == 6)
        msg = playing ? "F10  RESUME     ESC  SYSTEM" : "ESC  SYSTEM";
    if (menu == 4)
        msg = focus == 55   ? "CREATE A WINDOWS SHORTCUT WITH THE EX ICON"
              : focus == 39 ? "CHOOSE YOUR 512 KIB SATURN BIOS DUMP"
                            : "SELECT PROFILE   /   APPLIES ON GAME LOAD";
    if (menu == 5)
        msg = "F7 NEXT   SHIFT F7 PREV   ESC BACK";
    label(160, 228, msg, ice);
}
static void message(void) {
    if (SDL_GetTicks64() >= expires || !notice[0] || (padNotice && menu == 1))
        return;
    int n = (int)strlen(notice);
    int count = (n + 49) / 50;
    int height = count * 10 + 5;
    int y = menu == 1 ? 146 - height : 240 - height;
    box(0, y, 320, height, dark);
    box(0, y, 320, 1, chrome[4]);
    for (int i = 0; i < count; i++) {
        char line[51];
        snprintf(line, sizeof line, "%.50s", notice + 50 * i);
        label(160, y + 4 + i * 10, line, white);
    }
}
static void drawUI(void) {
    tick = (SDL_GetTicks64() / 33) % 10000000;
    if (!menu && !recording && !paused && (SDL_GetTicks64() >= expires || !notice[0])) {
        previousMenu = 0;
        return;
    }
    if (menu) {
        menuLayout();
        if (confirmExit) {
            if (menu == 7) {
                for (int y = 0; y < 240; y++)
                    for (int x = 0; x < 320; x++)
                        screen[y][x] = 0x90020b1d;
            } else
                landscape();
            frameBox(50, 76, 220, 88, false);
            metal(160, 88, "EXIT PROGRAM?", 2, 3, chrome);
            label(160, 112, recording ? "VIDEO WILL BE FINALIZED" : "UNSAVED PROGRESS WILL BE LOST", ice);
            option(57, "CANCEL", false);
            option(58, "EXIT", false);
        } else if (menu == 7)
            pausePage();
        else {
            landscape();
            if (menu == 1)
                mainPage();
            else
                submenu();
            if (menu != 1)
                footer();
        }
    } else {
        previousMenu = 0;
        memset(screen, 0, sizeof screen);
        if (recording) {
            char t[28];
            int sec = (int)(rec.frames / rec.hz);
            snprintf(t, sizeof t, "REC %02d:%02d", sec / 60, sec % 60);
            cut(239, 4, 77, 15, 3, dark);
            oval(247, 11, 3, 3, 0xff2649);
            label(282, 8, t, white);
        }
        if (paused) {
            frameBox(103, 102, 114, 36, true);
            metal(160, 112, "PAUSED", 2, 2, chrome);
        }
    }
    message();
    for (int y = 0; y < 240; y++)
        for (int x = 0; x < 320; x++)
            if (screen[y][x] && !(screen[y][x] & 0xff000000))
                screen[y][x] |= 0xff000000;
    int w = SDL_min(dw, dh * 4 / 3), h = SDL_min(dh, dw * 3 / 4);

    if (menu && menu != 7) {
        glClearColor(.01f, .005f, .04f, 1);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    glViewport((dw - w) / 2, (dh - h) / 2, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glColor3f(1, 1, 1);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, uiTexture);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 320, 240, GL_BGRA, GL_UNSIGNED_BYTE, screen);
    if (crt && menu && menu != 7 && w > 0 && h > 0) {
        glDisable(GL_BLEND);
        glDisable(GL_TEXTURE_2D);
        pvmLight(uiLight, 320, 240);
        gBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport((dw - w) / 2, (dh - h) / 2, w, h);
        pvmDraw(uiLight, w, h, true);
    } else
        quad(1);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
}
