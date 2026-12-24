/* Strict profile. Keep the requested profile separate from the loaded
   one: several libretro switches can only be changed at cold boot. */
#ifdef _WIN32
#include <bcrypt.h>
#else
#include <openssl/evp.h>
#endif
static bool strictLive;
static size_t workBytes;
static unsigned region;
static struct {
    Uint64 start, frames, pcm;
    double speed;
    unsigned window;
} meter;
static char profileError[128];
typedef struct {
    const char *key, *value;
    bool supported, requested;
} Rule;
#define MD(k, v) {"genesis_plus_gx_" k, v, false, false}
#define SS(k, v) {"beetle_saturn_" k, v, false, false}
static Rule mdRules[] = {MD("system_hw", "mega drive / genesis"),
                         MD("region_detect", "auto"),
                         MD("vdp_mode", "auto"),
                         MD("overclock", "100"),
                         MD("no_sprite_limit", "disabled"),
                         MD("enhanced_vscroll", "disabled"),
                         /* force_dtack = 0 allows the bus lockup path in GX core/mem68k.c. */
                         MD("force_dtack", "disabled"),
                         MD("addr_error", "enabled"),
                         MD("render", "double field"),
                         MD("ym2612", "nuked (ym2612)"),
                         MD("sound_output", "stereo"),
                         MD("audio_filter", "low-pass"),
                         MD("lowpass_range", "60"),
                         MD("blargg_ntsc_filter", "disabled"),
                         MD("add_on", "none"),
                         MD("lock_on", "disabled"),
                         {0}};
static Rule ssRules[] = {SS("region", "Auto Detect"),
                         SS("cpucache_emumode", "full"),
                         SS("sh2_interleave", "exact"),
                         SS("sh2_jit", "disabled"),
                         SS("jit_scsp", "disabled"),
                         SS("jit_scu", "disabled"),
                         SS("cart", "None"),
                         SS("cdimagecache", "disabled"),
                         SS("mpeg_card", "disabled"),
                         SS("mesh_transparency", "disabled"),
                         SS("horizontal_blend", "disabled"),
                         SS("deinterlacer", "weave"),
                         SS("save_method", "libretro"),
                         {0}};
#undef MD
#undef SS
static Rule *activeRules;
static void selectRules(int id) {
    strictLive = accuracy;
    activeRules = strictLive ? (id ? ssRules : mdRules) : NULL;
    for (Rule *r = activeRules; r && r->key; r++)
        r->requested = r->supported = false;
    memset(&meter, 0, sizeof meter);
    workBytes = 0;
    logcb(RETRO_LOG_INFO, "Profile: %s\n", strictLive ? "Hardware Accuracy" : "Standard");
}
static bool offered(const char *s, const char *wanted) {
    size_t n = strlen(wanted);
    while (s && *s) {
        const char *end = strchr(s, '|');
        if ((end ? (size_t)(end - s) : strlen(s)) == n && !memcmp(s, wanted, n))
            return true;
        s = end ? end + 1 : NULL;
    }
    return false;
}
static void checkOption(const char *key, const char *choices) {
    for (Rule *r = activeRules; r && r->key; r++)
        if (!strcmp(key, r->key)) {
            r->supported = offered(choices, r->value);
            if (!r->supported)
                logcb(RETRO_LOG_ERROR, "Unsupported value: %s=%s, available: %s\n", key, r->value, choices);
            return;
        }
}
static bool pinOption(struct retro_variable *var) {
    for (Rule *r = activeRules; r && r->key; r++)
        if (!strcmp(var->key, r->key)) {
            if (!r->requested)
                logcb(RETRO_LOG_INFO, "Profile option %s = %s\n", r->key, r->value);
            r->requested = true;
            var->value = r->value;
            return true;
        }
    return false;
}
static bool profileFail(const char *s) {
    copystr(profileError, s);
    say("%s", s);
    return false;
}
static bool verifyRules(void) {
    int count = 0, failures = 0;
    for (Rule *r = activeRules; r && r->key; r++) {
        count++;
        if (!r->supported || !r->requested) {
            failures++;
            logcb(RETRO_LOG_ERROR, "Core mismatch %s: offered=%d requested=%d\n", r->key, r->supported,
                  r->requested);
        }
    }
    if (failures)
        return profileFail("Core settings unsupported. See eX-dR1VE.log");
    logcb(RETRO_LOG_INFO, "Verified %d option requests\n", count);
    return true;
}
static bool validTiming(void) {
    double f = av.timing.fps;
    return ((region == RETRO_REGION_PAL && f >= 49 && f <= 51) ||
            (region == RETRO_REGION_NTSC && f >= 59 && f <= 61)) &&
           av.timing.sample_rate == 44100.0;
}
static bool inspectHardware(void) {
    region = core.get_region();
    workBytes = core.get_memory_size(RETRO_MEMORY_SYSTEM_RAM);
    logcb(RETRO_LOG_INFO, "Region %s, %.8f fps, stereo %.0f Hz, work RAM %zu bytes\n",
          region == RETRO_REGION_PAL ? "PAL" : "NTSC", av.timing.fps, av.timing.sample_rate, workBytes);
    if (!strictLive)
        return true;
    if (!verifyRules())
        return false;
    if (workBytes != (systemId ? 2097152u : 65536u))
        return profileFail("Core work RAM size differs from profile");
    if (!validTiming())
        return profileFail("Unexpected region or audio timing. See log");
    return true;
}
/* MD5 is used only to identify the two published 512 KiB dumps. */
static bool digestID(const unsigned char *buf, unsigned size, Uint8 out[16]) {
#ifdef _WIN32
    BCRYPT_ALG_HANDLE alg = NULL;
    BCRYPT_HASH_HANDLE hash = NULL;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_MD5_ALGORITHM, NULL, 0) != 0)
        return false;
    bool ok = BCryptCreateHash(alg, &hash, NULL, 0, NULL, 0, 0) == 0 &&
              BCryptHashData(hash, (PUCHAR)buf, size, 0) == 0 && BCryptFinishHash(hash, out, 16, 0) == 0;
    if (hash)
        BCryptDestroyHash(hash);
    BCryptCloseAlgorithmProvider(alg, 0);
    return ok;
#else
    unsigned int n = 0;
    return EVP_Digest(buf, size, out, &n, EVP_md5(), NULL) == 1 && n == 16;
#endif
}
static const char *biosFiles[] = {"BIOS/mpr-17933.bin", "BIOS/sega_101.bin"};
static const char *biosIDs[] = {"3240872c70984b6cbfda1586cab68dbe", "85ec9ca47d8f6807718151cbcca8b964"};
enum { ABSENT, VERIFIED, INVALID_DUMP };
static int biosState[2];
static const char *biosLabel[] = {"--", "OK", "INVALID"};
/* Read exactly one raw firmware image. Import the verified bytes, never
   a second read of the source file. Do not overwrite any existing dump. */
static int readFirmware(const char *path, Uint8 **bytes, char hex[33]) {
    *bytes = NULL;
    SDL_RWops *file = SDL_RWFromFile(path, "rb");
    if (!file)
        return ABSENT;
    const unsigned size = 524288;
    Uint8 digest[16];
    Uint8 *buf = SDL_RWsize(file) == size ? malloc(size) : NULL;
    bool ok = buf && SDL_RWread(file, buf, 1, size) == size && digestID(buf, size, digest);
    SDL_RWclose(file);
    if (!ok) {
        free(buf);
        return INVALID_DUMP;
    }
    for (int i = 0; i < 16; i++)
        snprintf(hex + i * 2, 3, "%02x", (unsigned)digest[i]);
    *bytes = buf;
    return !strcmp(hex, biosIDs[0]) || !strcmp(hex, biosIDs[1]) ? VERIFIED : INVALID_DUMP;
}
static int verifyFirmware(const char *path, const char *id) {
    Uint8 *data;
    char hex[33];
    int state = readFirmware(path, &data, hex);
    free(data);
    return state == VERIFIED && strcmp(id, hex) ? INVALID_DUMP : state;
}
static void scanFirmware(void) {
    for (int i = 0; i < 2; i++)
        biosState[i] = verifyFirmware(biosFiles[i], biosIDs[i]);
}
static bool storeFirmware(const char *dest, const Uint8 *data) {
    char tmp[100];
    snprintf(tmp, sizeof tmp, "BIOS/import-%llu-%llu.tmp", (unsigned long long)SDL_GetTicks64(),
             (unsigned long long)SDL_GetPerformanceCounter());
#ifdef _WIN32
    HANDLE fd = CreateFileA(tmp, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (fd == INVALID_HANDLE_VALUE)
        return false;
    DWORD wrote = 0;
    bool ok = WriteFile(fd, data, 524288, &wrote, NULL) && wrote == 524288 && FlushFileBuffers(fd);
    if (!CloseHandle(fd))
        ok = false;
    if (ok && MoveFileExA(tmp, dest, MOVEFILE_WRITE_THROUGH))
        return true;
    DeleteFileA(tmp);
    return false;
#else
    FILE *f = fopen(tmp, "wbx");
    if (!f)
        return false;
    bool ok = fwrite(data, 1, 524288, f) == 524288;
    if (fclose(f))
        ok = false;
    ok = ok && link(tmp, dest) == 0;
    remove(tmp);
    return ok;
#endif
}
static bool importFirmware(const char *path) {
    Uint8 *data;
    char hex[33];
    int state = readFirmware(path, &data, hex);
    if (state != VERIFIED) {
        free(data);
        say(state == ABSENT ? "Cannot read BIOS file"
                            : "Unrecognized dump. Select a raw 512 KiB Saturn BIOS");
        return false;
    }
    int which = strcmp(hex, biosIDs[0]) != 0;
    const char *dest = biosFiles[which];
    scanFirmware();
    bool installed = biosState[which] == VERIFIED;
    if (installed)
        say("Already verified   %s", dest);
    else if (biosState[which] == INVALID_DUMP)
        say("Move the invalid file first   %s", dest);
    else if (storeFirmware(dest, data)) {
        scanFirmware();
        installed = biosState[which] == VERIFIED;
        if (installed)
            say("Imported %s   Reopen Saturn disc", dest);
        else
            say("Could not verify %s", dest);
    } else
        say("Cannot copy BIOS. Check folder permissions.");
    free(data);
    return installed;
}

static bool strictMedia(const char *path, const char *ext, bool disc) {
    if (disc) {
        if (!SDL_strcasecmp(ext, ".iso"))
            return profileFail("Use a Saturn CUE, CHD or CCD in this mode");
        scanFirmware();
        for (int i = 0; i < 2; i++) {
            logcb(RETRO_LOG_INFO, "%s: %s\n", biosFiles[i], biosLabel[biosState[i]]);
            if (biosState[i] == INVALID_DUMP)
                return profileFail(i ? "Check BIOS/sega_101.bin (JP)" : "Check BIOS/mpr-17933.bin (US/EU)");
        }
        if (!biosState[0] && !biosState[1])
            return profileFail("Saturn requires a BIOS. Use System / Import BIOS");
        return true;
    }
    SDL_RWops *rom = SDL_RWFromFile(path, "rb");
    if (!rom)
        return profileFail("Cartridge cannot be read");
    Sint64 size = SDL_RWsize(rom);
    unsigned char head[16] = {0};
    bool header = SDL_RWseek(rom, 256, RW_SEEK_SET) == 256 && SDL_RWread(rom, head, 1, 16) == 16;
    SDL_RWclose(rom);
    if (!header || size < 512 || size > 32 * 1024 * 1024)
        return profileFail("Cartridge size outside the GX loading range");
    /* The GX mapper database, not the frontend, determines accessible banks. */
    logcb(RETRO_LOG_INFO, "Cartridge %lld bytes. %s\n", (long long)size,
          !memcmp(head, "SEGA SSF", 8) ? "SSF header, banks handled by GX"
                                       : (size > 4194304 ? "Large cartridge, verify target mapper on hardware"
                                                         : "GX cartridge mapping"));
    return true;
}
static void sampleTiming(void) {
    Uint64 t = SDL_GetPerformanceCounter(), freq = SDL_GetPerformanceFrequency();
    meter.frames++;
    meter.pcm += samples;
    if (!meter.start) {
        meter.start = t;
        meter.window = 0;
        return;
    }
    meter.window++;
    if (t - meter.start >= freq) {
        meter.speed = (double)meter.window * freq / (t - meter.start);
        meter.start = t;
        meter.window = 0;
    }
}
static void reportSession(void) {
    if (!meter.frames)
        return;
    logcb(RETRO_LOG_INFO, "Session: %llu core frames, %llu stereo samples, last active window %.3f fps\n",
          (unsigned long long)meter.frames, (unsigned long long)meter.pcm, meter.speed);
}
