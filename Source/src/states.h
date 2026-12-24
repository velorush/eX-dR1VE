/* Per-game, per-core snapshots. Native x64 format, independent of battery saves.
   The display buffer is kept so loading while paused also restores the picture. */
#define MAX_SNAPSHOT (96u * 1024u * 1024u)
typedef struct {
    uint32_t magic, revision, backend, version, bytes, format, width, height;
    uint64_t gameTag;
    int64_t stamp;
    uint32_t checksum, headerCRC;
} Snapshot;
static int slot = 1;
static char slotPath[256], slotInfo[64];
static struct {
    Uint8 *data;
    int length;
} ramSlots[11];
static void clearSessionStates(void) {
    for (int i = 1; i <= 10; i++)
        free(ramSlots[i].data);
    memset(ramSlots, 0, sizeof ramSlots);
}
static SDL_RWops *stateReader(void) {
    if (sessionOnly)
        return ramSlots[slot].data ? SDL_RWFromConstMem(ramSlots[slot].data, ramSlots[slot].length) : NULL;
    return SDL_RWFromFile(slotPath, "rb");
}
static uint64_t gameTag;
static uint32_t versionTag;

static void fingerprint(const char *path) {
    SDL_RWops *f = SDL_RWFromFile(path, "rb");
    if (!f)
        return;
    Sint64 len = SDL_RWsize(f);
    static unsigned char block[65536];
    gameTag ^= (uint64_t)len;
    int chunks = systemId ? 8 : 512;
    for (int j = 0; j < chunks; j++) {
        Sint64 pos = (Sint64)j * sizeof block;
        if (systemId && len > 8 * (Sint64)sizeof block)
            pos = (len - sizeof block) * j / 7;
        if (pos >= len || SDL_RWseek(f, pos, RW_SEEK_SET) < 0)
            break;
        size_t got = SDL_RWread(f, block, 1, sizeof block);
        for (size_t a = 0; a < got; a++)
            gameTag = (gameTag ^ block[a]) * 1099511628211ULL;
    }
    SDL_RWclose(f);
}
static void slotStatus(void) {
    if (!playing)
        return;
    snprintf(slotPath, sizeof slotPath,
             strictLive ? "States/HW-%d-%016llx-%02d.state" : "States/%d-%016llx-%02d.state", systemId,
             (unsigned long long)gameTag, slot);
    SDL_RWops *f = stateReader();
    copystr(slotInfo, "EMPTY");
    if (!f)
        return;
    Snapshot h;
    copystr(slotInfo, "CHECK FILE");
    if (SDL_RWread(f, &h, sizeof h, 1) == 1 &&
        h.headerCRC == SDL_crc32(0, &h, offsetof(Snapshot, headerCRC)) && h.gameTag == gameTag) {
        time_t t = (time_t)h.stamp;
        struct tm *tm = localtime(&t);
        if (tm)
            strftime(slotInfo, sizeof slotInfo, "%Y-%m-%d  %H:%M:%S", tm);
        if (h.version != versionTag)
            copystr(slotInfo, "DIFFERENT CORE VERSION");
    }
    SDL_RWclose(f);
}
/* Cache thumbnails on entry to the browser. The saved game image follows
   the core payload, so browsing never executes or decodes core state. */
static struct {
    uint32_t picture[33][44];
    bool filled;
    char info[64], path[256];
} tiles[11];
static bool refreshTiles = true;
static void scanSlots(void) {
    int selected = slot;
    memset(tiles, 0, sizeof tiles);
    for (slot = 1; slot <= 10; slot++) {
        slotStatus();
        copystr(tiles[slot].info, slotInfo);
        copystr(tiles[slot].path, slotPath);
        SDL_RWops *f = stateReader();
        if (!f)
            continue;
        Snapshot h;
        if (SDL_RWread(f, &h, sizeof h, 1) == 1 && h.magic == 0x58535231 && h.revision == 1 &&
            h.headerCRC == SDL_crc32(0, &h, offsetof(Snapshot, headerCRC)) && h.gameTag == gameTag &&
            h.backend == (unsigned)systemId && h.version == versionTag && h.bytes > 0 &&
            h.bytes <= MAX_SNAPSHOT && h.width > 0 && h.width <= 2048 && h.height > 0 && h.height <= 1024 &&
            h.format == (unsigned)pixelFormat) {
            int bpp = h.format == 1 ? 4 : 2;
            unsigned pitch = bpp * h.width;
            bool ok = SDL_RWsize(f) == (Sint64)(sizeof h + h.bytes + pitch * h.height);
            for (unsigned y = 0; y < 33 && ok; y++) {
                unsigned char row[8192];
                Sint64 offset = sizeof h + h.bytes + ((2 * y + 1) * h.height / 66) * pitch;
                ok = SDL_RWseek(f, offset, RW_SEEK_SET) == offset && SDL_RWread(f, row, 1, pitch) == pitch;
                if (!ok)
                    break;
                for (unsigned x = 0; x < 44; x++) {
                    uint32_t v = 0;
                    memcpy(&v, row + ((2 * x + 1) * h.width / 88) * bpp, bpp);
                    if (bpp == 2) {
                        unsigned bits = h.format == 2 ? 6 : 5;
                        v = ((((v >> (bits + 5)) & 31) * 255 / 31) << 16) |
                            ((((v >> 5) & ((1u << bits) - 1)) * 255 / ((1u << bits) - 1)) << 8) |
                            ((v & 31) * 255 / 31);
                    }
                    tiles[slot].picture[y][x] = 0xff000000 | v;
                }
            }
            tiles[slot].filled = ok;
            if (!ok)
                copystr(tiles[slot].info, "CHECK FILE");
        }
        SDL_RWclose(f);
    }
    slot = selected;
    slotStatus();
    refreshTiles = false;
}
static void chooseTile(int i) {
    if (i < 1 || i > 10 || refreshTiles)
        return;
    slot = i;
    copystr(slotInfo, tiles[i].info);
    copystr(slotPath, tiles[i].path);
}

static void identifyGame(void) {
    if (!playing)
        return;
    slot = 1;
    gameTag = 14695981039346656037ULL;
    struct retro_system_info info = {0};
    core.get_system_info(&info);
    const char *v = info.library_version ? info.library_version : "";
    versionTag = SDL_crc32(0, v, strlen(v));
    if (strictLive)
        versionTag = SDL_crc32(versionTag, "HW-1", 4);
    fingerprint(game);
    const char *ext = strrchr(game, '.');
    if (systemId && ext && !SDL_strcasecmp(ext, ".cue")) {
        char buf[8193] = {0};
        SDL_RWops *f = SDL_RWFromFile(game, "rb");
        if (f) {
            SDL_RWread(f, buf, 1, sizeof buf - 1);
            SDL_RWclose(f);
        }
        char *p = strchr(buf, '"'), *end = p ? strchr(p + 1, '"') : NULL;
        if (end) {
            *end = 0;
            p++;
            if (!strstr(p, "..") && !strchr(p, ':') && *p != '/' && *p != '\\') {
                char path[PATHLEN];
                int n = (int)(base(game) - game);
                if (snprintf(path, sizeof path, "%.*s%s", n, game, p) < (int)sizeof path)
                    fingerprint(path);
            }
        }
    } else if (systemId && ext && !SDL_strcasecmp(ext, ".ccd")) {
        char path[PATHLEN];
        copystr(path, game);
        strcpy(path + (ext - game), ".img");
        fingerprint(path);
    }
    slotStatus();
}
static void selectSlot(int delta) {
    if (!playing) {
        say("Open a game first");
        return;
    }
    slot = (slot - 1 + 10 + delta) % 10 + 1;
    slotStatus();
    if (menu != 5)
        say("Slot %02d   %s", slot, slotInfo);
}
static bool stateSave(void) {
    refreshTiles = true;
    if (!playing || !frameW || !frameH) {
        say("Start a game before saving");
        return false;
    }
    size_t len = core.serialize_size();
    if (!len || len > MAX_SNAPSHOT) {
        say("Save states unavailable for this core");
        return false;
    }
    unsigned char *data = calloc(1, len);
    if (!data || !core.serialize(data, len)) {
        free(data);
        say("Core could not create the state");
        return false;
    }
    size_t image = (size_t)pitchBytes * frameH;
    Snapshot h = {0x58535231, 1,          systemId, versionTag, (uint32_t)len, pixelFormat, frameW, frameH,
                  gameTag,    time(NULL), 0,        0};
    h.checksum = SDL_crc32(SDL_crc32(0, data, len), pixels, image);
    h.headerCRC = SDL_crc32(0, &h, offsetof(Snapshot, headerCRC));
    if (sessionOnly) {
        size_t total = sizeof h + len + image;
        Uint8 *buf = malloc(total);
        if (!buf) {
            free(data);
            say("Not enough memory to save this slot");
            return false;
        }
        memcpy(buf, &h, sizeof h);
        memcpy(buf + sizeof h, data, len);
        memcpy(buf + sizeof h + len, pixels, image);
        free(data);
        free(ramSlots[slot].data);
        ramSlots[slot].data = buf;
        ramSlots[slot].length = (int)total;
        slotStatus();
        say("Saved slot %02d   Current session only", slot);
        return true;
    }
    char tmp[300];
    snprintf(tmp, sizeof tmp, "%s.tmp", slotPath);
    FILE *f = fopen(tmp, "wb");
    bool ok = f && fwrite(&h, sizeof h, 1, f) == 1 && fwrite(data, 1, len, f) == len &&
              fwrite(pixels, 1, image, f) == image;
    if (f && fclose(f))
        ok = false;
    free(data);
#ifdef _WIN32
    if (ok)
        ok = MoveFileExA(tmp, slotPath, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    if (ok)
        ok = rename(tmp, slotPath) == 0;
#endif
    if (!ok) {
        remove(tmp);
        say("Could not save slot %02d. Check free space.", slot);
        return false;
    }
    slotStatus();
    say("Saved slot %02d", slot);
    return true;
}
static bool stateLoad(void) {
    if (!playing) {
        say("Open a game first");
        return false;
    }
    SDL_RWops *f = stateReader();
    if (!f) {
        say("Slot %02d is empty", slot);
        return false;
    }
    Snapshot h;
    bool valid = SDL_RWread(f, &h, sizeof h, 1) == 1 && h.magic == 0x58535231 && h.revision == 1 &&
                 h.headerCRC == SDL_crc32(0, &h, offsetof(Snapshot, headerCRC)) &&
                 h.backend == (unsigned)systemId && h.gameTag == gameTag && h.version == versionTag &&
                 h.width > 0 && h.width <= 2048 && h.height > 0 && h.height <= 1024 &&
                 h.format == (unsigned)pixelFormat && h.bytes && h.bytes <= MAX_SNAPSHOT;
    if (!valid) {
        SDL_RWclose(f);
        say("Incompatible or damaged state");
        return false;
    }
    size_t pitch = h.width * (h.format == 1 ? 4 : 2), image = pitch * h.height;
    unsigned char *data = malloc(h.bytes + image);
    valid = data && SDL_RWsize(f) == (Sint64)(sizeof h + h.bytes + image) &&
            SDL_RWread(f, data, 1, h.bytes + image) == h.bytes + image &&
            SDL_crc32(SDL_crc32(0, data, h.bytes), data + h.bytes, image) == h.checksum;
    SDL_RWclose(f);
    if (!valid) {
        free(data);
        say("Incomplete or damaged state");
        return false;
    }
    size_t n = core.serialize_size();
    if (!n || n > MAX_SNAPSHOT || (!sessionOnly && n != h.bytes)) {
        free(data);
        say("Incompatible state size");
        return false;
    }
    unsigned char *backup = calloc(1, n);
    if (!backup || !core.serialize(backup, n)) {
        free(data);
        free(backup);
        say("Cannot back up the running game");
        return false;
    }
    bool ok = core.unserialize(data, h.bytes);
    if (!ok) {
        bool restored = core.unserialize(backup, n);
        say(restored ? "Load rejected. Game restored." : "Restore failed. Reopen this game.");
    } else {
        frameW = h.width;
        frameH = h.height;
        pitchBytes = (int)pitch;
        memcpy(pixels, data + h.bytes, image);
        dirty = true;
        samples = 0;
        flushAudio();
        say("Loaded slot %02d", slot);
    }
    free(backup);
    free(data);
    return ok;
}
