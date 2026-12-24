/* Pixel-art eX monogram. Render each ICO resolution on its own pixel
   grid so even the 16-pixel taskbar glyph keeps a one-pixel counter. */
#include <stdint.h>
#include <stdio.h>
typedef uint32_t RGB;
static RGB emblem(int x, int y, int n) {
    int g = n <= 24 ? 16 : 32;
    int u = x * g / n, v = y * g / n;
    int left = u < g / 2 ? u : g - 1 - u, top = v < g / 2 ? v : g - 1 - v;
    int corner = g / 8;
    if (left + top < corner)
        return 0;
    RGB bg = 0x060c20;
    int rim = left < top ? left : top;
    if (left + top - corner < rim)
        rim = left + top - corner;
    if (rim == 0)
        bg = v < g / 2 ? 0xa9d9ff : 0x355d92;
    else if (rim == 1 && g == 32)
        bg = v < g / 2 ? 0x4d729f : 0x20345a;
    else
        bg = v < g / 2 ? 0x172b4e : 0x091327;
    if (g == 16) {
        static const int e[] = {14, 17, 31, 16, 15};
        static const int X[] = {99, 99, 54, 28, 28, 54, 99, 99};
        if (v >= 6 && v <= 10 && u >= 2 && u <= 6 && (e[v - 6] & (16 >> (u - 2))))
            return v < 9 ? 0xffffff : 0xbfe2ff;
        if (v >= 4 && v <= 11 && u >= 7 && u <= 13 && (X[v - 4] & (64 >> (u - 7))))
            return v <= 6 ? 0xd4fbff : v < 9 ? 0x1d9ff0 : 0x41eeff;
        return bg;
    }
    static const char *lower[] = {"0011111100", "0111111110", "1110000111", "1110000111", "1111111111",
                                  "1111111111", "1110000000", "1110000000", "0111111111", "0011111110"};
    static const int silver[] = {0xffffff, 0xdef2ff, 0xa0bddb, 0x7d99b9, 0xffffff,
                                 0x536e98, 0x8db5df, 0xb5cfe9, 0xe6faff, 0xffffff};
    static const int aqua[] = {0xffffff, 0xc0fbff, 0x78edff, 0x28caed, 0x40defe, 0x75eeff,
                               0xcdfbff, 0xffffff, 0x1362c0, 0x197ed5, 0x1a9de7, 0x26c4f7,
                               0x30ddfc, 0x5beaff, 0x98f6ff, 0xdafbff};
    for (int shadow = 0; shadow < 2; shadow++) {
        int j = v - shadow;
        int a = u - 3 - (21 - j) / 5;
        if (j >= 12 && j < 22 && a >= 0 && a < 10 && lower[j - 12][a] == '1')
            return shadow ? 0x395078 : silver[j - 12];
        int b = j - 8;
        if (b >= 0 && b < 16) {
            int d = (b < 8 ? b : 15 - b) * 5 / 7;
            int k = u - 14 - (15 - b) / 5;
            if ((k >= d && k < d + 4) || (k >= 9 - d && k < 13 - d))
                return shadow ? 0x075097 : aqua[b];
        }
    }
    if (v == 25 && u >= 6 && u <= 24)
        return u < 11 ? 0x3da9f7 : 0x1f548e;
    if (v == 6 && u >= 7 && u <= 14)
        return 0x517695;
    if ((u == 9 && v >= 4 && v <= 8) || (v == 6 && u >= 7 && u <= 11))
        return 0xf3ffff;
    return bg;
}

static FILE *out;
static void le(int n, unsigned v) {
    while (n--) {
        fputc(v & 255, out);
        v >>= 8;
    }
}
static int maskStride(int n) { return ((n + 31) / 32) * 4; }
static int bytes(int n) { return 40 + n * (4 * n + maskStride(n)); }
static void makeImage(int n) {
    le(4, 40);
    le(4, n);
    le(4, 2 * n);
    le(2, 1);
    le(2, 32);
    le(4, 0);
    le(4, n * n * 4);
    for (int k = 0; k < 4; k++)
        le(4, 0);
    uint8_t mask[256][32] = {{0}};
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            RGB c = emblem(x, n - 1 - y, n);
            if (!c)
                mask[y][x / 8] |= 128 >> (x % 8);
            le(4, c ? c | 0xff000000u : 0);
        }
    for (int y = 0; y < n; y++)
        fwrite(mask[y], 1, maskStride(n), out);
}
int main(void) {
    static const int sizes[] = {16, 20, 24, 32, 40, 48, 64, 96, 128, 256};
    int count = sizeof sizes / sizeof *sizes, offset = 6 + 16 * count;
    out = fopen("ex-monogram.ico", "wb");
    if (!out)
        return 1;
    le(2, 0);
    le(2, 1);
    le(2, count);
    for (int i = 0; i < count; i++) {
        int n = sizes[i];
        le(1, n);
        le(1, n);
        le(2, 0);
        le(2, 1);
        le(2, 32);
        le(4, bytes(n));
        le(4, offset);
        offset += bytes(n);
    }
    for (int i = 0; i < count; i++)
        makeImage(sizes[i]);
    return fclose(out) != 0;
}
