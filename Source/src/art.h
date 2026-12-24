/* eX-dR1VE's menu is drawn in a 320 x 240 pixel buffer. */
typedef unsigned RGB;
static RGB screen[240][320];
static const RGB dark = 0x040a1c, ice = 0x87edff, white = 0xf6fbff, sky = 0x9caee0;
static const RGB chrome[] = {0x091427, 0x142743, 0x29466c, 0x47638b, 0x7291b5,
                             0xa2bbd4, 0xd1e4f4, 0xeffbff, 0xffffff};
static const RGB blue[] = {0x050b20, 0x0d1a3b, 0x183165, 0x305591, 0x4c79be,
                           0x699de3, 0x77c8ff, 0xc0fcff, 0xffffff};
static const RGB neon[] = {0x022440, 0x054b72, 0x116bb3, 0x169fe1, 0x23cff7,
                           0x5ae8ff, 0xa0f6ff, 0xe2ffff, 0xffffff};
static int tick;
static void dot(int x, int y, RGB c) {
    if ((unsigned)x < 320 && (unsigned)y < 240)
        screen[y][x] = c;
}
static void box(int x, int y, int w, int h, RGB c) {
    for (int j = SDL_max(y, 0); j < SDL_min(y + h, 240); j++)
        for (int i = SDL_max(x, 0); i < SDL_min(x + w, 320); i++)
            screen[j][i] = c;
}
static void cut(int x, int y, int w, int h, int r, RGB c) {
    for (int j = 0; j < h; j++) {
        int d = SDL_max(0, r - SDL_min(j, h - 1 - j));
        box(x + d, y + j, w - d * 2, 1, c);
    }
}
static void oval(int x, int y, int w, int h, RGB c) {
    for (int j = -h; j <= h; j++) {
        int d = (int)(sqrtf(1.f - (j * j) / (float)(h * h)) * w + .35f);
        box(x - d, y + j, 2 * d + 1, 1, c);
    }
}
static void crossStar(int x, int y, int r, RGB c) {
    if (r < 1)
        return;
    box(x - r, y, r * 2 + 1, 1, c);
    box(x, y - r, 1, r * 2 + 1, c);
    if (r >= 4)
        box(x - 1, y - 1, 3, 3, c);
    box(x - r / 2, y, r / 2 * 2 + 1, 1, white);
    box(x, y - r / 2, 1, r / 2 * 2 + 1, white);
}
static const unsigned char glyph[128][7] = {['e'] = {0, 0, 14, 17, 31, 16, 15},
                                            ['d'] = {1, 1, 15, 17, 17, 17, 15},
                                            ['A'] = {14, 17, 17, 31, 17, 17, 17},
                                            ['B'] = {30, 17, 17, 30, 17, 17, 30},
                                            ['C'] = {15, 16, 16, 16, 16, 16, 15},
                                            ['D'] = {30, 17, 17, 17, 17, 17, 30},
                                            ['E'] = {31, 16, 16, 30, 16, 16, 31},
                                            ['F'] = {31, 16, 16, 30, 16, 16, 16},
                                            ['G'] = {15, 16, 16, 23, 17, 17, 15},
                                            ['H'] = {17, 17, 17, 31, 17, 17, 17},
                                            ['I'] = {31, 4, 4, 4, 4, 4, 31},
                                            ['J'] = {7, 2, 2, 2, 2, 18, 12},
                                            ['K'] = {17, 18, 20, 24, 20, 18, 17},
                                            ['L'] = {16, 16, 16, 16, 16, 16, 31},
                                            ['M'] = {17, 27, 21, 21, 17, 17, 17},
                                            ['N'] = {17, 25, 25, 21, 19, 19, 17},
                                            ['O'] = {14, 17, 17, 17, 17, 17, 14},
                                            ['P'] = {30, 17, 17, 30, 16, 16, 16},
                                            ['Q'] = {14, 17, 17, 17, 21, 18, 13},
                                            ['R'] = {30, 17, 17, 30, 20, 18, 17},
                                            ['S'] = {15, 16, 16, 14, 1, 1, 30},
                                            ['T'] = {31, 4, 4, 4, 4, 4, 4},
                                            ['U'] = {17, 17, 17, 17, 17, 17, 14},
                                            ['V'] = {17, 17, 17, 17, 17, 10, 4},
                                            ['W'] = {17, 17, 17, 21, 21, 27, 17},
                                            ['X'] = {17, 17, 10, 4, 10, 17, 17},
                                            ['Y'] = {17, 17, 10, 4, 4, 4, 4},
                                            ['Z'] = {31, 1, 2, 4, 8, 16, 31},
                                            ['0'] = {14, 17, 19, 21, 25, 17, 14},
                                            ['1'] = {4, 12, 4, 4, 4, 4, 14},
                                            ['2'] = {30, 1, 1, 14, 16, 16, 31},
                                            ['3'] = {30, 1, 1, 14, 1, 1, 30},
                                            ['4'] = {2, 6, 10, 18, 31, 2, 2},
                                            ['5'] = {31, 16, 16, 30, 1, 1, 30},
                                            ['6'] = {14, 16, 16, 30, 17, 17, 14},
                                            ['7'] = {31, 1, 2, 4, 8, 8, 8},
                                            ['8'] = {14, 17, 17, 14, 17, 17, 14},
                                            ['9'] = {14, 17, 17, 15, 1, 1, 14},
                                            ['-'] = {0, 0, 0, 31},
                                            ['+'] = {0, 4, 4, 31, 4, 4},
                                            ['.'] = {0, 0, 0, 0, 0, 6, 6},
                                            ['%'] = {25, 25, 2, 4, 8, 19, 19},
                                            [':'] = {0, 4, 4, 0, 4, 4},
                                            ['/'] = {1, 1, 2, 4, 8, 16, 16},
                                            ['_'] = {0, 0, 0, 0, 0, 0, 31},
                                            ['<'] = {1, 2, 4, 8, 4, 2, 1},
                                            ['>'] = {16, 8, 4, 2, 4, 8, 16},
                                            ['!'] = {4, 4, 4, 4, 4, 0, 4},
                                            ['?'] = {14, 17, 1, 2, 4, 0, 4},
                                            ['('] = {2, 4, 8, 8, 8, 4, 2},
                                            [')'] = {8, 4, 2, 2, 2, 4, 8},
                                            ['='] = {0, 0, 31, 0, 31}};
static int letter(char c) { return c >= 'a' && c <= 'z' ? c - 32 : ((unsigned char)c >= 128 ? '?' : c); }
static void word(int x, int y, const char *s, RGB c) {
    for (; *s; s++, x += 6)
        for (int j = 0; j < 7; j++)
            for (int i = 0; i < 5; i++)
                if (glyph[letter(*s)][j] & (16 >> i))
                    dot(x + i, y + j, c);
}
static void label(int cx, int y, const char *s, RGB c) {
    int x = cx - 3 * (int)strlen(s);
    word(x + 1, y + 1, s, dark);
    word(x, y, s, c);
}
static void metal(int cx, int y, const char *s, int scale, int skew, const RGB *p) {
    static unsigned char face[42][320];
    memset(face, 0, sizeof face);
    int h = scale * 7, stroke = scale >= 3 ? 2 : 1, step = 6 * scale + stroke;
    int start = cx - ((int)strlen(s) * step - scale + skew) / 2;
    for (int k = 0; s[k]; k++)
        for (int j = 0; j < h; j++) {
            int x = start + k * step + skew * (h - 1 - j) / (h - 1);
            for (int i = 0; i < 5; i++)
                if (glyph[s[k] == 'e' || s[k] == 'd' ? (int)s[k] : letter(s[k])][j / scale] & (16 >> i))
                    for (int a = 0; a < scale + stroke; a++)
                        if ((unsigned)(x + i * scale + a) < 320)
                            face[j + 1][x + i * scale + a] = 1;
        }
    int depth = scale == 4 ? 4 : 2;
    for (int j = 1; j <= h; j++)
        for (int i = 1; i < 319; i++)
            if (face[j][i]) {
                box(i - 1, y + j - 2, 3, depth + 3, dark);
            }
    for (int j = 1; j <= h; j++)
        for (int i = 1; i < 319; i++)
            if (face[j][i])
                box(i, y + j, 1, depth, p[1]);
    for (int j = 1; j <= h; j++)
        for (int i = 1; i < 319; i++)
            if (face[j][i]) {
                int band = (j - 1) * 16 / h;
                static const int ramp[] = {7, 6, 5, 4, 5, 6, 7, 8, 2, 3, 4, 5, 6, 7, 6, 5};
                int v = ramp[band];
                if (!face[j + 1][i])
                    v = 3;
                if (!face[j][i + 1])
                    v = SDL_max(v - 2, 2);
                if (scale == 2)
                    v = SDL_max(v, 4);
                if (!face[j - 1][i])
                    v = 8;
                else if (!face[j][i - 1])
                    v = 7;
                // A narrow moving reflection on the title's beveled face.
                if (scale == 4 && p == chrome) {
                    int dist = abs(i + j / 2 - ((tick * 4) % 640 - 10));
                    if (dist < 8)
                        v = SDL_min(v + (dist < 3 ? 4 : 2), 8);
                }
                dot(i, y + j - 1, p[v]);
            }
}
static void gem(int x, int y, int r) {
    for (int j = -r; j <= r; j++)
        for (int i = abs(j) - r; i <= r - abs(j); i++) {
            int d = abs(i) + abs(j);
            RGB c = d == r       ? dark
                    : d == r - 1 ? chrome[j < 0 ? 7 : 4]
                    : d == r - 2 ? chrome[1]
                    : j < 0      ? (i < 0 ? 0xbdfbff : 0x37e1ff)
                                 : (i < 0 ? 0x128ddb : 0x2441b3);
            if (d < r - 4)
                c = 0x24ceff;
            dot(x + i, y + j, c);
        }
    dot(x - 1, y - 1, white);
}
static void wing(int cx, int cy, int side) {
    for (int f = 3; f >= 0; f--) {
        int length = 34 - f * 6;
        for (int i = 0; i < length; i++) {
            int x = cx + i * side, y = cy + f * 4 - i / 5;
            int size = SDL_min(6, (length - i + 1) / 2 + 1);
            box(x, y, 1, size + 1, dark);
            box(x, y, 1, size, blue[3]);
            box(x, y, 1, SDL_max(1, size - 2), blue[5]);
            dot(x, y, blue[7]);
            if (size >= 5)
                dot(x, y + 1, blue[6]);
        }
    }
    gem(cx, cy + 5, 7);
}
static unsigned hash2(unsigned n) {
    n ^= n >> 16;
    n *= 0x7feb352d;
    n ^= n >> 15;
    n *= 0x846ca68b;
    return n ^ (n >> 16);
}
/* Original night harbor. The city is fixed in world space. Only lights,
   stars, the occasional meteor and reflections change with time. */
static RGB mixRGB(RGB a, RGB b, int n, int d) {
    RGB c = 0;
    for (int k = 0; k <= 16; k += 8)
        c |= ((((a >> k) & 255) * (d - n) + ((b >> k) & 255) * n) / d) << k;
    return c;
}
static void tower(int x, int y, int w, int layer, unsigned seed) {
    const RGB shadow[] = {0x412164, 0x1b1646, 0x080a21};
    const RGB edge[] = {0x7f3680, 0x504287, 0x253259};
    const RGB lit[] = {0xff8a59, 0xffdb83, 0x71dafa, 0xaf8dff, 0xfb619e};
    RGB glass = lit[seed % 5];
    y += 15;
    int end = 124 + layer * 3;
    if (seed & 1) {
        box(x + w / 4, y - 4, w / 2, 4, shadow[layer]);
        box(x + w / 4, y - 4, w / 2, 1, edge[layer]);
    }
    if (layer && (seed & 4)) {
        int mast = x + w / 2;
        box(mast, y - 13, 1, 13, shadow[layer]);
        box(mast - 1, y - 6, 3, 6, shadow[layer]);
        if ((tick + (int)(seed % 61)) % 65 < 32) {
            box(mast - 1, y - 14, 3, 2, 0xa62963);
            dot(mast, y - 14, 0xff9b8b);
        }
    }
    box(x, y, w, end - y, shadow[layer]);
    box(x, y, w, 1, edge[layer]);
    box(x + w - 2, y, 2, end - y, mixRGB(edge[layer], shadow[layer], 2, 3));
    if (layer && (seed & 8))
        box(x + 1, y + 1, w - 3, 1, glass);
    for (int v = y + 3; v < end - 1; v += layer ? 4 : 3)
        for (int u = x + 2; u < x + w - 3; u += 3) {
            unsigned p = hash2(seed + v * 777 + u);
            if ((p & 7) > 4)
                continue;
            RGB c = mixRGB(shadow[layer], glass, layer == 0 ? 2 : 1 + p % 6, 7);
            box(u, v, layer ? 2 : 1, 1, c);
            if (layer == 2 && (p & 16))
                box(u, v + 1, 2, 1, mixRGB(c, shadow[layer], 1, 2));
        }
}
static void landscape(void) {
    static const RGB hues[] = {0x03051a, 0x0b0b33, 0x17134c, 0x35206a, 0x7a3079, 0xee5c80};
    for (int y = 0; y < 105; y++) {
        int n = y / 21;
        box(0, y, 320, 1, mixRGB(hues[n], hues[n + 1], y % 21, 21));
    }
    for (unsigned i = 1; i <= 180; i++) {
        unsigned h = hash2(585 + i);
        int x = h % 320, y = (h >> 12) % 86;
        int t = (tick + h % 153) % 114, a = abs(57 - t);
        if (i % 7 == 0 && a < 8)
            crossStar(x, y, 1 + (7 - a) / 3, 0x77c8ff);
        else
            dot(x, y, mixRGB(screen[y][x], i % 4 ? 0x9fe0ff : 0xffbbdc, 1 + (57 - a) / 10, 8));
    }
    int t = tick % 245;
    if (t < 45) {
        int x = 238 - 3 * t, y = 24 + t;
        for (int i = 14; i >= 0; i--)
            dot(x + i, y - i / 3, mixRGB(0xdefaff, screen[y - i / 3][x + i], i, 15));
    }
    for (int y = 21; y <= 71; y++)
        for (int x = 267; x < 320; x++) {
            int r = (x - 292) * (x - 292) + (y - 46) * (y - 46);
            if (r < 625)
                dot(x, y, mixRGB(screen[y][x], 0x5951bc, 625 - r, 1100));
        }
    oval(292, 46, 12, 12, 0x717ee3);
    oval(292, 46, 11, 11, 0xade6ff);
    oval(291, 45, 10, 10, 0xeafcff);
    oval(286, 45, 2, 2, 0xc0eaff);
    oval(290, 41, 1, 1, 0xc0eaff);
    box(293, 51, 14, 1, 0x9286da);
    box(298, 53, 18, 1, 0x6559a9);
    /* Leave room for the larger stretch of sky above the city. */
    memmove(screen[15], screen[0], 105 * sizeof screen[0]);
    for (int y = 0; y < 15; y++)
        box(0, y, 320, 1, hues[0]);
    for (int l = 0; l < 3; l++) {
        for (int x = -4, j = 1; x < 320; j++) {
            unsigned h = hash2(j + 84 * l);
            int w = 7 + l * 4 + h % 9;
            int y = 74 + l * 8 + (h >> 9) % 21;
            tower(x, y, w, l, h);
            x += w - 1;
        }
        if (l == 1) {
            tower(2, 53, 17, l, 15);
            tower(23, 66, 13, l, 9);
            tower(135, 67, 13, l, 15);
            tower(176, 63, 14, l, 29);
            tower(302, 70, 19, l, 13);
            tower(154, 58, 9, l, 14);
            tower(150, 65, 17, l, 9);
            tower(147, 75, 23, l, 8);
            box(156, 83, 1, 31, 0x63acfa);
            box(160, 83, 1, 31, 0xd365b8);
        }
    }
    box(0, 130, 320, 110, 0x080820);
    for (int x = 0; x < 320; x += 4)
        dot(x, 129, x % 12 ? 0x8c7cff : 0xffc690);
    for (int y = 131; y < 168; y++)
        for (int x = 0; x < 320; x += 2) {
            unsigned h = hash2(y * 107 + x + tick / 5);
            RGB c = screen[260 - y][(x + h % 7 + 317) % 320];
            box(x, y, 2, 1, mixRGB(0x0d0e35, c, 1 + h % 5, 8 + (y - 131) / 2));
        }
}

static void frameBox(int x, int y, int w, int h, bool lit) {
    const RGB *p = lit ? neon : blue;
    cut(x - 1, y - 1, w + 2, h + 4, 5, dark);
    cut(x, y, w, h, 4, p[3]);
    cut(x + 1, y + 1, w - 2, h - 2, 3, p[lit ? 7 : 5]);
    cut(x + 2, y + 2, w - 4, h - 4, 2, p[2]);
    cut(x + 3, y + 3, w - 6, h - 6, 2, lit ? 0x093364 : 0x07132d);
    box(x + 5, y + 3, w - 10, 1, lit ? 0x175686 : 0x142d59);
    box(x + 5, y + h - 4, w - 10, 1, 0x06051b);
}
static void arrow(int x, int y, int dir) {
    for (int i = 0; i < 8; i++) {
        int h = 7 - i;
        box(x + i * dir, y - h, 1, 2 * h + 3, dark);
        box(x + i * dir, y - h, 1, 2 * h + 1, chrome[3]);
        box(x + i * dir, y - h, 1, h + 1, chrome[6]);
        dot(x + i * dir, y - h, chrome[8]);
    }
}
static void sparkle(int x, int y, int delay) {
    int t = (tick + delay) % 95;
    if (t < 16)
        crossStar(x, y, 1 + SDL_min(t, 15 - t) * 2 / 3, chrome[7]);
}

// Cartridge housing, inset label and exposed contacts.
static void cartridge(int cx, int cy) {
    int x = cx - 37, y = cy - 26;
    cut(x - 2, y - 2, 79, 59, 6, dark);
    cut(x - 5, y + 9, 85, 32, 3, dark);
    cut(x, y + 3, 75, 52, 5, chrome[1]);
    cut(x - 3, y + 11, 81, 27, 2, chrome[2]);
    cut(x, y, 75, 52, 4, chrome[3]);
    cut(x + 1, y, 72, 50, 4, chrome[7]);
    cut(x + 2, y + 2, 70, 47, 3, chrome[5]);
    for (int j = 4; j < 48; j++) {
        int extend = (j >= 11 && j < 38) ? 3 : 0;
        int v = j < 9 ? 6 : j < 21 ? 5 : j < 37 ? 4 : 5;
        box(x - extend, y + j, 74 + extend * 2, 1, chrome[v]);
        dot(x - extend, y + j, chrome[7]);
        dot(x + 73 + extend, y + j, chrome[2]);
        if (j == 11 || j == 37)
            box(x - extend, y + j, 74 + extend * 2, 1, chrome[j == 11 ? 7 : 2]);
    }
    for (int k = 0; k < 2; k++) {
        int a = x + (k ? 65 : 2);
        for (int j = 0; j < 7; j++) {
            box(a, y + 14 + j * 3, 7, 2, chrome[2]);
            box(a, y + 15 + j * 3, 7, 1, chrome[6]);
        }
        for (int j = 0; j < 2; j++) {
            int b = y + 6 + j * 36;
            oval(a + 3, b, 2, 2, chrome[2]);
            box(a + 2, b - 1, 3, 2, chrome[6]);
            dot(a + 3, b - 1, white);
            dot(a + 3, b, chrome[2]);
        }
    }
    cut(x + 10, y + 1, 55, 43, 2, chrome[7]);
    cut(x + 10, y, 55, 43, 2, chrome[2]);
    cut(x + 12, y, 51, 41, 1, chrome[1]);
    box(x + 13, y, 49, 40, dark);
    for (int j = 0; j < 38; j++)
        box(x + 14, y + j, 47, 1, blue[1 + SDL_min(j / 7, 3)]);
    for (int j = 0; j < 3; j++)
        box(x + 14, y + 1 + j * 2, 47, 1, chrome[6 - j]);
    for (int i = 0; i < 47; i++) {
        int a = abs(i - 23);
        int h = SDL_clamp((a - 5) / 2 + (int)(hash2(i / 3) % 4), 0, 11);
        box(x + 14 + i, y + 38 - h, 1, h, blue[1]);
    }
    metal(cx, y + 7, "16", 3, 3, chrome);
    box(cx - 12, y + 30, 25, 10, blue[1]);
    label(cx, y + 31, "BIT", white);
    box(x + 6, y + 46, 63, 2, chrome[2]);
    box(x + 6, y + 46, 63, 1, chrome[7]);
    box(x + 10, y + 49, 55, 6, dark);
    for (int j = 0; j < 18; j++) {
        box(x + 11 + j * 3, y + 50, 2, 4, chrome[4]);
        box(x + 11 + j * 3, y + 50, 1, 3, chrome[7]);
    }
    sparkle(x + 3, y + 2, 4);
    sparkle(x + 68, y + 39, 49);
}
static void compactDisc(int x, int y) {
    for (int j = -33; j <= 35; j++)
        for (int i = -33; i <= 33; i++) {
            int r2 = i * i + j * j;
            if (r2 > 33 * 33) {
                if (i * i + (j - 2) * (j - 2) < 33 * 33)
                    dot(x + i, y + j, dark);
                continue;
            }
            int r = (int)sqrtf(r2);
            if (r < 5)
                continue;
            double a = atan2((double)j, (double)i);
            int axis = (int)((a + 3.141593) * 128 / 3.141593);
            int phase = (axis + 16 + (int)(4 * sin(tick * .057))) % 128;
            int v = phase < 4     ? 8
                    : phase < 9   ? 7
                    : phase < 14  ? 6
                    : phase < 22  ? 5
                    : phase < 32  ? 4
                    : phase < 41  ? 3
                    : phase < 45  ? 5
                    : phase < 55  ? 6
                    : phase < 66  ? 5
                    : phase < 78  ? 4
                    : phase < 89  ? 3
                    : phase < 98  ? 2
                    : phase < 104 ? 3
                    : phase < 111 ? 4
                    : phase < 117 ? 5
                    : phase < 124 ? 6
                                  : 7;
            if (r == 13 || r == 26 || r == 28)
                v = SDL_min(v + 1, 8);
            if (r == 29 || r == 12)
                v = 2;
            if (r == 30)
                v = (i + j < 0) ? 8 : 5;
            if (r == 31)
                v = (i + j < 0) ? 6 : 2;
            if (r >= 32)
                v = -1;
            if (r == 11 || r == 6)
                v = i + j < 0 ? 8 : 3;
            if (r == 10)
                v = 2;
            if (r < 10 && r > 6)
                v = i + j < 0 ? 4 : 6;
            if (r == 5)
                v = 1;
            RGB color = v < 0 ? dark : chrome[v];
            if (r > 14 && r < 29 && v >= 3) {
                int f = (phase + r / 4) % 64;
                if (f < 14)
                    color = mixRGB(color, f < 5 ? 0x49eaff : f < 10 ? 0x908cff : 0xe5aeff, 1, 2);
            }
            dot(x + i, y + j, color);
        }
    // Dark enamel lettering on the reflective surface.
    cut(x - 10, y + 13, 21, 12, 3, chrome[6]);
    cut(x - 9, y + 14, 19, 10, 2, chrome[0]);
    label(x, y + 15, "32", chrome[7]);
    sparkle(x - 20, y - 22, 53);
    sparkle(x + 23, y + 19, 7);
}
static void monitorIcon(int x, int y) {
    cut(x - 17, y - 13, 35, 25, 3, chrome[1]);
    cut(x - 17, y - 14, 35, 24, 3, chrome[7]);
    cut(x - 16, y - 13, 33, 23, 2, chrome[4]);
    box(x - 15, y - 12, 31, 20, chrome[5]);
    cut(x - 15, y - 12, 26, 20, 2, chrome[2]);
    cut(x - 14, y - 11, 24, 18, 2, dark);
    for (int j = 0; j < 14; j++)
        box(x - 12, y - 9 + j, 20, 1, blue[j % 2 ? 3 : 5]);
    for (int j = 0; j < 10; j++)
        box(x - 11, y - 9 + j, 10 - j, 1, blue[j % 2 ? 5 : 7]);
    for (int j = 0; j < 2; j++) {
        oval(x + 13, y - 8 + j * 6, 2, 2, chrome[1]);
        dot(x + 13, y - 9 + j * 6, white);
    }
    for (int j = 0; j < 3; j++)
        box(x + 12, y + 2 + j * 2, 3, 1, chrome[2]);
    box(x - 9, y + 10, 18, 3, chrome[3]);
    box(x - 12, y + 12, 24, 2, chrome[6]);
    box(x - 12, y + 14, 24, 1, chrome[2]);
}
static void padIcon(int x, int y) {
    for (int j = -11; j <= 11; j++)
        for (int i = -21; i <= 21; i++) {
            int a = abs(i);
            int q = abs(a - 12);
            if (q * q + (j - 1) * (j - 1) > 98 && !(a < 13 && j >= -10 && j <= 4 + a / 3))
                continue;
            int v = j < -7 ? 7 : j < -5 ? 6 : j < 0 ? 5 : j < 6 ? 4 : 3;
            if (j > 6 && a > 6)
                v = 2;
            if (a > 19)
                v = i < 0 ? 7 : 2;
            dot(x + i, y + j, chrome[v]);
        }
    for (int k = 0; k < 2; k++) {
        box(x - 17 + k, y - 2 + k, 11, 4, k ? dark : chrome[7]);
        box(x - 14 + k, y - 5 + k, 4, 10, k ? dark : chrome[7]);
    }
    box(x - 2, y - 5, 6, 2, chrome[1]);
    box(x - 2, y - 5, 5, 1, dark);
    for (int j = 0; j < 3; j++) {
        int a = x + 7 + j * 5, b = y + 2 - j * 2;
        oval(a, b, 2, 2, dark);
        box(a - 1, b - 1, 3, 3, 0xce1749);
        dot(a - 1, b - 1, white);
        dot(a - 1, b - 5, chrome[1]);
        dot(a, b - 5, chrome[1]);
    }
}
static void gearIcon(int x, int y) {
    for (int j = -16; j <= 16; j++)
        for (int i = -16; i <= 16; i++) {
            float a = atan2f(j, i);
            int r = (int)sqrtf(i * i + j * j);
            int rim = cosf(a * 8) > .03 ? 15 : 11;
            if (r > rim || r < 5)
                continue;
            int v = i + j < 0 ? 6 : 4;
            if (r == rim)
                v = i + j < 0 ? 8 : 2;
            else if (r == rim - 1)
                v = i + j < 0 ? 7 : 3;
            if (r == 10)
                v = 3;
            if (r == 9 || r == 6)
                v = 7;
            if (r == 5)
                v = 2;
            dot(x + i, y + j, chrome[v]);
        }
}
static void cameraIcon(int x, int y) {
    for (int j = 0; j < 2; j++) {
        int a = x - 11 + j * 13, b = y - 8;
        oval(a, b, 6, 6, chrome[2]);
        oval(a, b - 1, 6, 6, chrome[6]);
        oval(a, b - 1, 5, 5, chrome[4]);
        for (int k = 0; k < 4; k++)
            oval(a + (k % 2 ? 2 : -2), b - 1 + (k > 1 ? 2 : -2), 1, 1, dark);
    }
    for (int i = 0; i < 9; i++)
        box(x + 10 + i, y + 2 - i, 1, 5 + i * 2, chrome[i == 8 ? 7 : i < 3 ? 3 : 5]);
    cut(x - 18, y - 2, 27, 15, 2, chrome[2]);
    cut(x - 18, y - 3, 27, 14, 2, chrome[7]);
    cut(x - 17, y - 2, 25, 12, 1, chrome[4]);
    box(x - 15, y, 19, 8, chrome[2]);
    box(x - 14, y + 1, 17, 6, dark);
    oval(x - 10, y + 4, 2, 2, 0xff3657);
    box(x - 6, y + 3, 7, 2, chrome[5]);
}
