/* The cores are separate shared libraries. */
#define API(X)                                                                                               \
    X(init)                                                                                                  \
    X(deinit)                                                                                                \
    X(api_version)                                                                                           \
    X(get_system_info)                                                                                       \
    X(get_system_av_info)                                                                                    \
    X(set_environment)                                                                                       \
    X(set_video_refresh)                                                                                     \
    X(set_audio_sample) X(set_audio_sample_batch) X(set_input_poll) X(set_input_state)                       \
        X(set_controller_port_device) X(load_game) X(get_memory_size) X(get_memory_data) X(unload_game)      \
            X(run) X(reset) X(get_region) X(serialize_size) X(serialize) X(unserialize)
#define DECLARE(f) __typeof__(&retro_##f) f;
static struct {
    API(DECLARE)
} core;
static void *module;
static bool initialized;
static bool sessionOnly;
static void clearSessionStates(void);
static int pixelFormat, frameW, frameH, pitchBytes;
static unsigned char pixels[2048 * 1024 * 4];
static bool dirty;
static int16_t pcm[32768];
static int samples;
static SDL_AudioDeviceID output;
static double fps;
static int rate;
static struct retro_system_av_info av;
#include "accuracy.h"
static char varNames[256][96], varValues[256][128];
static int variables;
static bool envcb(unsigned cmd, void *data) {
    switch (cmd) {
    case RETRO_ENVIRONMENT_SET_SERIALIZATION_QUIRKS:
        sessionOnly = ((*(uint64_t *)data & RETRO_SERIALIZATION_QUIRK_SINGLE_SESSION) != 0);
        return true;
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
        ((struct retro_log_callback *)data)->log = logcb;
        return true;
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
        *(const char **)data = bios;
        return true;
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
        *(const char **)data = saves;
        return true;
    case RETRO_ENVIRONMENT_GET_INPUT_BITMASKS:
        return true;
    case RETRO_ENVIRONMENT_GET_CAN_DUPE:
        *(bool *)data = true;
        return true;
    case RETRO_ENVIRONMENT_GET_LANGUAGE:
        *(unsigned *)data = RETRO_LANGUAGE_ENGLISH;
        return true;
    case RETRO_ENVIRONMENT_GET_INPUT_MAX_USERS:
        *(unsigned *)data = 2;
        return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
        *(bool *)data = false;
        return true;
    case RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION:
        *(unsigned *)data = 0;
        return true;
    case RETRO_ENVIRONMENT_SET_VARIABLES: {
        variables = 0;
        for (struct retro_variable *v = data; v && v->key && variables < 256; v++) {
            const char *s = v->value ? strchr(v->value, ';') : NULL;
            if (!s)
                continue;
            s++;
            while (*s == ' ')
                s++;
            checkOption(v->key, s);
            copystr(varNames[variables], v->key);
            copystr(varValues[variables], s);
            char *sep = strchr(varValues[variables], '|');
            if (sep)
                *sep = 0;
            variables++;
        }
        return true;
    }
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
        struct retro_variable *v = data;
        v->value = NULL;
        if (pinOption(v))
            return true;
        for (int j = 0; j < variables; j++)
            if (!strcmp(v->key, varNames[j])) {
                v->value = varValues[j];
                break;
            }
        static const char *opts[][2] = {
            {"genesis_plus_gx_ym2612", "nuked (ym2612)"}, {"genesis_plus_gx_no_sprite_limit", "disabled"},
            {"beetle_saturn_cpucache_emumode", "full"},   {"beetle_saturn_sh2_interleave", "exact"},
            {"beetle_saturn_sh2_jit", "disabled"},        {"beetle_saturn_jit_scsp", "disabled"},
            {"beetle_saturn_jit_scu", "disabled"},        {"beetle_saturn_save_method", "libretro"},
            {"yabause_addon_cartridge", "none"},          {"yabause_frameskip", "disabled"},
            {"yabause_force_hle_bios", "enabled"}};
        for (int j = 0; j < COUNT(opts); j++)
            if (!strcmp(v->key, opts[j][0])) {
                v->value = opts[j][1];
                logcb(RETRO_LOG_INFO, "%s = %s\n", v->key, v->value);
                break;
            }
        return v->value != NULL;
    }
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        pixelFormat = *(enum retro_pixel_format *)data;
        return pixelFormat >= 0 && pixelFormat <= 2;
    case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO:
        av = *(struct retro_system_av_info *)data;
        return true;
    case RETRO_ENVIRONMENT_SET_GEOMETRY:
        av.geometry = *(struct retro_game_geometry *)data;
        return true;
    case RETRO_ENVIRONMENT_SET_MESSAGE:
        logcb(RETRO_LOG_INFO, "%s\n", ((struct retro_message *)data)->msg);
        return true;
    case RETRO_ENVIRONMENT_SHUTDOWN:
        shutdownCore = true;
        return true;
    default:
        return false;
    }
}
static void video(const void *src, unsigned w, unsigned h, size_t pitch) {
    if (!src || src == RETRO_HW_FRAME_BUFFER_VALID || w > 2048 || h > 1024 || !w || !h)
        return;
    int stride = w * (pixelFormat == RETRO_PIXEL_FORMAT_XRGB8888 ? 4 : 2);
    if (pitch < (unsigned)stride)
        return;
    for (unsigned y = 0; y < h; y++)
        memcpy(pixels + y * stride, (const char *)src + y * pitch, stride);
    frameW = w;
    frameH = h;
    pitchBytes = stride;
    dirty = true;
}
static size_t sound(const int16_t *p, size_t n) {
    if (p && n > 0 && n <= 16384 - samples) {
        memcpy(pcm + 2 * samples, p, n * 4);
        samples += n;
    }
    return n;
}
static void stereo(int16_t l, int16_t r) {
    int16_t pair[] = {l, r};
    sound(pair, 1);
}
static void flushAudio(void) {
    if (output)
        SDL_ClearQueuedAudio(output);
}
static void audioSetup(void) {
    if (output)
        SDL_CloseAudioDevice(output);
    rate = (int)round(av.timing.sample_rate);
    fps = av.timing.fps;
    if (rate < 8000 || rate > 192000)
        rate = 44100;
    if (!(fps > 20 && fps < 120))
        fps = 60;
    SDL_AudioSpec want = {0};
    want.freq = rate;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 512;
    output = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    if (output)
        SDL_PauseAudioDevice(output, 0);
    else
        say("Audio output unavailable. Recording still works.");
    logcb(RETRO_LOG_INFO, "Clock %.8f fps, stereo %d Hz, audio device %d\n", fps, rate, output);
}
static void battery(bool writing) {
    size_t n = core.get_memory_size(RETRO_MEMORY_SAVE_RAM);
    if (!n || n > 32 * 1024 * 1024)
        return;
    void *p = core.get_memory_data(RETRO_MEMORY_SAVE_RAM);
    if (!p)
        return;
    if (!writing) {
        FILE *f = fopen(sram, "rb");
        if (!f)
            return;
        fseek(f, 0, SEEK_END);
        long size = ftell(f);
        rewind(f);
        if (size == (long)n) {
            void *temp = malloc(n);
            if (temp && fread(temp, 1, n, f) == n)
                memcpy(p, temp, n);
            free(temp);
        }
        fclose(f);
        return;
    }
    char tmp[PATHLEN + 6];
    snprintf(tmp, sizeof tmp, "%s.tmp", sram);
    FILE *f = fopen(tmp, "wb");
    if (!f) {
        say("Could not write save RAM");
        return;
    }
    bool ok = fwrite(p, 1, n, f) == n;
    if (fclose(f) != 0)
        ok = false;
#ifdef _WIN32
    if (ok)
        ok = MoveFileExA(tmp, sram, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    if (ok)
        ok = rename(tmp, sram) == 0;
#endif
    if (!ok)
        say("Save RAM write failed");
}
static void unload(void) {
    if (playing)
        reportSession();
    strictLive = false;
    activeRules = NULL;
    clearSessionStates();
    if (output) {
        SDL_CloseAudioDevice(output);
        output = 0;
    }
    if (playing) {
        battery(true);
        core.unload_game();
    }
    if (initialized)
        core.deinit();
    if (module)
        SDL_UnloadObject(module);
    module = NULL;
    initialized = playing = paused = shutdownCore = false;
    frameW = frameH = samples = variables = pixelFormat = dirty = 0;
    memset(&av, 0, sizeof av);
}
static void devices(void) {
    unsigned device =
        systemId ? RETRO_DEVICE_JOYPAD : RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, buttons == 6 ? 1 : 0);
    core.set_controller_port_device(0, device);
    core.set_controller_port_device(1, device);
}
static bool boot(int which) {
    if (accuracy && which == 2)
        return profileFail("Hardware Accuracy requires Beetle Saturn");
    systemId = which;
    sessionOnly = which == 2;
    const char *libs[] = {"genesis_plus_gx", "mednafen_saturn", "yabause"};
    char path[PATHLEN + 80];
    snprintf(path, sizeof path, "%s%s_libretro.", root, libs[which]);
#ifdef _WIN32
    strcat(path, "dll");
#else
    strcat(path, "so");
#endif
    module = SDL_LoadObject(path);
    if (!module) {
        logcb(RETRO_LOG_ERROR, "%s\n", SDL_GetError());
        return false;
    }
#define BIND(f)                                                                                              \
    core.f = SDL_LoadFunction(module, "retro_" #f);                                                          \
    if (!core.f)                                                                                             \
        goto bad;
    API(BIND)
    if (core.api_version() != RETRO_API_VERSION)
        goto bad;
    struct retro_system_info info = {0};
    core.get_system_info(&info);
    logcb(RETRO_LOG_INFO, "\n%s %s\n", info.library_name, info.library_version);
    selectRules(which);
    core.set_environment(envcb);
    core.set_video_refresh(video);
    core.set_audio_sample(stereo);
    core.set_audio_sample_batch(sound);
    core.set_input_poll(inputPoll);
    core.set_input_state(inputRead);
    core.init();
    initialized = true;
    struct retro_game_info file = {game, NULL, 0, NULL};
    if (!info.need_fullpath && !which)
        file.data = SDL_LoadFile(game, &file.size);
    bool loaded = core.load_game(&file);
    SDL_free((void *)file.data);
    if (!loaded) {
        if (strictLive)
            verifyRules();
        goto bad;
    }
    playing = true;
    devices();
    core.get_system_av_info(&av);
    if (!inspectHardware()) {
        core.unload_game();
        playing = false;
        goto bad;
    }
    char stem[160];
    copystr(stem, base(game));
    for (char *p = stem; *p; p++)
        if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || *p == '-'))
            *p = '_';
    snprintf(sram, sizeof sram, "Saves/%d-%s.srm", which, stem);
    battery(false);
    audioSetup();
    menu = 0;
    return true;
bad:
    unload();
    return false;
}
static void stopCapture(void);
static bool openGame(const char *path) {
    profileError[0] = 0;
    char temp[PATHLEN];
    copystr(temp, path);
    const char *ext = strrchr(temp, '.');
    if (!ext || !exists(temp)) {
        say("Game file not found");
        return false;
    }
    bool disc = !SDL_strcasecmp(ext, ".cue") || !SDL_strcasecmp(ext, ".chd") ||
                !SDL_strcasecmp(ext, ".ccd") || !SDL_strcasecmp(ext, ".iso");
    if (!disc && SDL_strcasecmp(ext, ".bin") && SDL_strcasecmp(ext, ".md") && SDL_strcasecmp(ext, ".gen") &&
        SDL_strcasecmp(ext, ".smd")) {
        say("Extract the game first. Open a Genesis ROM or Saturn CUE / CHD.");
        return false;
    }
    if (strlen(temp) > 245) {
        say("Use a shorter path for this game (245 bytes maximum)");
        return false;
    }
    if (!disc && !SDL_strcasecmp(ext, ".bin")) {
        SDL_RWops *f = SDL_RWFromFile(temp, "rb");
        if (f) {
            Sint64 n = SDL_RWsize(f);
            SDL_RWclose(f);
            if (n > 32 * 1024 * 1024) {
                say("For a Saturn disc, open the CUE file next to the BIN.");
                return false;
            }
        }
    }
    if (accuracy && !strictMedia(temp, ext, disc))
        return false;
    stopCapture();
    unload();
    copystr(game, temp);
    menu = 1;
    if (!disc) {
        if (boot(0))
            return true;
        if (!profileError[0])
            say("Genesis load failed. Check eX-dR1VE.log.");
        return false;
    }
    if (accuracy) {
        if (boot(1)) {
            say("Hardware Accuracy  /  Beetle Saturn");
            return true;
        }
        if (!profileError[0])
            say("Check disc tracks and matching regional BIOS");
        return false;
    }
    bool hasBIOS = exists("BIOS/sega_101.bin") || exists("BIOS/mpr-17933.bin");
    if (preferred != 2 && hasBIOS && boot(1)) {
        say("Beetle Saturn  /  Full CPU cache  /  Exact sync");
        return true;
    }
    if (preferred == 1) {
        say("Check the Saturn disc and regional BIOS in the BIOS folder.");
        return false;
    }
    if (boot(2)) {
        say("Yabause  /  Emulated BIOS  /  Reduced compatibility");
        return true;
    }
    say("Saturn load failed. Check disc tracks and BIOS files.");
    return false;
}
