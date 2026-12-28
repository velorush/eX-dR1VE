#include "shortcut.h"
static double deadline;
static void titles(void) {
    char title[600] = "eX-dR1VE    /    Genesis + Saturn";
    if (playing)
        snprintf(title, sizeof title, "eX-dR1VE    /    %.245s    /    %s    /    %.3f Hz%s%s%s", base(game),
                 names[systemId], fps, crt ? "    /    " : "", crt ? crtNames[crtStyle] : "", recording ? "    /    REC" : "");
    if (playing ? strictLive : accuracy)
        SDL_strlcat(title, "    /    Hardware Accuracy", sizeof title);
    SDL_SetWindowTitle(window, title);
}
static void switchGame(const char *file) {
    confirmExit = false;
    if (openGame(file))
        identifyGame();
    else if (accuracy && strstr(profileError, "BIOS") && (!biosState[0] && !biosState[1])) {
        menu = 4;
        previousMenu = 4;
        focus = 39;
        action = 0;
        flushAudio();
    }
    meter.start = 0;
    deadline = 0;
    binding = -1;
    titles();
}
static void chooser(int filter) {
#ifdef _WIN32
    wchar_t path[4096] = {0};
    OPENFILENAMEW dialog = {0};
    SDL_SysWMinfo wm;
    SDL_VERSION(&wm.version);
    if (SDL_GetWindowWMInfo(window, &wm))
        dialog.hwndOwner = wm.info.win.window;
    dialog.lStructSize = sizeof dialog;
    dialog.lpstrFile = path;
    dialog.nMaxFile = COUNT(path);
    dialog.lpstrFilter = L"All supported games\0*.bin;*.md;*.gen;*.smd;*.cue;*.chd;*.ccd;*.iso\0Genesis "
                         L"cartridges\0*.bin;*.md;*.gen;*.smd\0Saturn discs\0*.cue;*.chd;*.ccd;*.iso\0\0";
    if (filter == 3) {
        dialog.lpstrTitle = L"Import your Saturn BIOS dump (512 KiB)";
        dialog.lpstrFilter = L"Saturn BIOS dump\0*.bin;*.rom;*.bios\0All files\0*.*\0\0";
    }
    dialog.nFilterIndex = filter == 3 ? 1 : filter + 1;
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST | OFN_EXPLORER;
    flushAudio();
    meter.start = 0;
    SDL_ShowCursor(SDL_ENABLE);
    if (GetOpenFileNameW(&dialog)) {
        char dest[PATHLEN];
        if (WideCharToMultiByte(CP_UTF8, 0, path, -1, dest, sizeof dest, NULL, NULL)) {
            if (filter == 3)
                importFirmware(dest);
            else
                switchGame(dest);
        } else
            say("Selected path is too long");
    }
    if (!menu)
        SDL_ShowCursor(SDL_DISABLE);
    deadline = 0;
#else
    say("Drop the game onto the window, or pass its path on the command line.");
#endif
}
static void hotkey(SDL_Keycode k, int mods);
static void toggleFullscreen(void) {
    static SDL_Rect bounds;
    static bool maximized;
    Uint32 flags = SDL_GetWindowFlags(window);
    bool enter = !(flags & SDL_WINDOW_FULLSCREEN);
    if (enter) {
        maximized = (flags & SDL_WINDOW_MAXIMIZED) != 0;
        SDL_GetWindowPosition(window, &bounds.x, &bounds.y);
        SDL_GetWindowSize(window, &bounds.w, &bounds.h);
    }
    int result = SDL_SetWindowFullscreen(window, enter ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
    fullscreen = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0;
    if (result < 0 || fullscreen != enter) {
        say("Fullscreen change failed. Check display settings.");
        logcb(RETRO_LOG_ERROR, "SDL fullscreen: %s\n", SDL_GetError());
    } else if (!enter) {
        if (maximized)
            SDL_MaximizeWindow(window);
        else if (bounds.w > 0 && bounds.h > 0) {
            SDL_SetWindowSize(window, bounds.w, bounds.h);
            SDL_SetWindowPosition(window, bounds.x, bounds.y);
        }
    }
    SDL_GL_GetDrawableSize(window, &dw, &dh);
    mouseMoved = click = false;
    deadline = 0;
}
static void toggleCapture(void) {
    if (recording) {
        stopCapture();
        return;
    }
    if (!playing) {
        say("Open a game first");
        return;
    }
    int before = menu;
    bool wasPaused = paused;
    menu = 0;
    paused = false;
    startCapture();
    if (!recording) {
        menu = before;
        paused = wasPaused;
    }
}
static void enterSlots(void) {
    slotReturn = menu == 7 ? 7 : 1;
    menu = 5;
    refreshTiles = true;
    slotStatus();
}
static void uiAction(int id) {
    if (!id)
        return;
    if (binding >= 0 && id < 40)
        return;
    if (confirmExit) {
        if (id == 58)
            quit = true;
        if (id == 57) {
            confirmExit = false;
            focus = 56;
            expires = 0;
        }
        return;
    }
    if (id == 56) {
        if (!playing)
            quit = true;
        else {
            confirmExit = true;
            focus = 57;
            expires = 0;
            click = mouseMoved = false;
        }
        return;
    }
    if (id == 55)
        desktopLink();
    if (id >= 100 && id <= 111) {
        hotkey(SDLK_F1 + id - 100, 0);
        return;
    }
    if (id < 4)
        menu = (menu == 5 && id == 1) ? slotReturn : id;
    if (id == 8)
        toggleCapture();
    if (id == 9)
        toggleFullscreen();
    if (id >= 61 && id <= 70) {
        chooseTile(id - 60);
        focus = tiles[slot].filled ? 53 : 52;
    }
    if (id == 54) {
#ifdef _WIN32
        if ((INT_PTR)ShellExecuteW(NULL, L"open", L"States", NULL, NULL, SW_SHOWNORMAL) <= 32)
            say("Could not open the States folder");
#else
        say("States are in the States folder");
#endif
    }
    if (id == 4 && playing) {
        menu = 0;
        paused = false;
    }
    if (id == 6) {
        menu = 4;
        scanFirmware();
    }
    if (id == 28 || id == 29) {
        accuracy = id == 29;
        scanFirmware();
        if (playing)
            say(accuracy != strictLive ? "Reopen the game to change profile" : "Current profile retained");
    }
    if (id == 39)
        chooser(3);
    if (id == 37) {
        menu = 6;
        scanFirmware();
    }
    if (id == 38) {
        menu = 4;
        scanFirmware();
    }
    if (id == 7 && playing) {
        enterSlots();
    }
    if (id == 52)
        stateSave();
    if (id == 53 && stateLoad()) {
        menu = 0;
        paused = false;
    }
    if (id == 5) {
#ifdef _WIN32
        ShellExecuteW(NULL, L"open", L"Captures", NULL, NULL, SW_SHOWNORMAL);
#else
        say("Captures are in the Captures folder next to the executable.");
#endif
    }
    if (id >= 10 && id <= 12)
        chooser(id - 10);
    if (id >= 20 && id <= 22 && !accuracy) {
        preferred = id - 20;
        if (playing && systemId)
            say("Saturn core changes apply when you reopen the disc");
    }
    if (id == 24 || id == 25) {
        buttons = id == 24 ? 3 : 6;
        if (playing && !systemId)
            devices();
    }
    if (id >= CRT_FIRST && id <= CRT_OFF) {
        crt = id != CRT_OFF;
        if (crt)
            crtStyle = id - CRT_FIRST;
        expires = 0;
        settings(true);
    }
    if (id >= 30 && id < 36) {
        int *values[] = {&lines, &split, &glow};
        int *v = values[(id - 30) / 2];
        *v = SDL_clamp(*v + (id % 2 ? 5 : -5), 0, 100);
        crt = 1;
    }
    if (id == 36) {
        crt = 1;
        crtStyle = 0;
        lines = split = 80;
        glow = 43;
    }
    if (id >= 40 && id <= 41 && pads[id - 40].js) {
        beginRemap(id - 40);
    }
    if (id == 42 || id == 43) {
        binding = -1;
        Pad *p = &pads[id - 42];
        remove(p->config);
        memset(p->map, -1, sizeof p->map);
        say("Default mapping restored");
    }
    if (id >= 20 && id <= 36)
        settings(true);
    titles();
    deadline = 0;
}
static void hotkey(SDL_Keycode k, int mods) {
    if (confirmExit) {
        if (k == SDLK_ESCAPE) {
            action = 0;
            uiAction(57);
        } else if (k == SDLK_KP_ENTER || k == SDLK_RETURN)
            nav(START);
        else if (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN)
            nav(RIGHT);
        return;
    }
    if (binding >= 0) {
        if (k == SDLK_ESCAPE)
            binding = -1;
        else if (k == SDLK_SPACE && pads[whichPad].js)
            bindKey(SDL_JoystickInstanceID(pads[whichPad].js), -1);
        return;
    }
    if (k == SDLK_ESCAPE && playing && (menu == 0 || menu == 7)) {
        expires = 0;
        menu = menu ? 0 : 7;
        paused = false;
        if (menu) {
            slotStatus();
            flushAudio();
            previousMenu = 0;
        }
        action = 0;
        click = mouseMoved = false;
        deadline = 0;
        return;
    }
    if (menu && !(mods & (KMOD_ALT | KMOD_CTRL))) {
        switch (k) {
        case SDLK_LEFT:
            nav(LEFT);
            return;
        case SDLK_RIGHT:
            nav(RIGHT);
            return;
        case SDLK_UP:
            nav(UP);
            return;
        case SDLK_DOWN:
            nav(DOWN);
            return;
        case SDLK_KP_ENTER:
        case SDLK_RETURN:
            nav(START);
            return;
        case SDLK_ESCAPE:
            if (menu > 1) {
                menu = menu == 6 ? 4 : menu == 5 ? slotReturn : 1;
                action = 0;
                expires = 0;
                return;
            }
            break;
        }
    }
    if (k == SDLK_F12 || (k == SDLK_o && (mods & KMOD_CTRL)))
        chooser(0);
    if (k == SDLK_F1 || k == SDLK_ESCAPE) {
        expires = 0;
        if (playing) {
            menu = menu && menu != 7 ? 0 : 1;
            paused = false;
        } else
            menu = 1;
    }
    if (k == SDLK_F2)
        menu = menu == 3 ? (playing ? 0 : 1) : 3;
    if (k == SDLK_F3) {
        if (mods & KMOD_SHIFT) {
            crtStyle = (crtStyle + 1) % COUNT(crtNames);
            crt = 1;
        } else
            crt = !crt;
        settings(true);
        if (menu == 2) {
            focus = displayFocus();
            expires = 0;
        } else if (crt)
            say("%s CRT", crtNames[crtStyle]);
        else
            say("Original pixels");
    }
    if (k == SDLK_F4)
        menu = menu == 2 ? (playing ? 0 : 1) : 2;
    if (k == SDLK_F5) {
        toggleCapture();
    }
    if (k == SDLK_F6) {
        stateSave();
        deadline = 0;
    }
    if (k == SDLK_F7) {
        selectSlot((mods & KMOD_SHIFT) ? -1 : 1);
        if (menu == 5 && focus >= 61)
            focus = 60 + slot;
    }
    if (k == SDLK_F8) {
        if (stateLoad() && menu) {
            menu = 0;
            paused = false;
        }
        deadline = 0;
    }
    if (k == SDLK_F9) {
        if (playing) {
            if (menu == 5)
                menu = slotReturn == 7 ? 7 : 0;
            else
                enterSlots();
            expires = 0;
            deadline = 0;
        } else
            say("Open a game first");
    }
    if (k == SDLK_F10) {
        expires = 0;
        if (menu == 6)
            menu = playing ? 0 : 4;
        else {
            scanFirmware();
            menu = 6;
        }
        deadline = 0;
    }
    if (k == SDLK_F11 || ((mods & KMOD_ALT) && (k == SDLK_RETURN || k == SDLK_KP_ENTER))) {
        toggleFullscreen();
    }
    if (k == SDLK_p && playing && !menu)
        paused = !paused;
    if (k == SDLK_r && (mods & KMOD_CTRL) && playing) {
        core.reset();
        say("Console reset");
    }

    if (menu || paused)
        flushAudio();
    if (k == SDLK_F1 || k == SDLK_F2 || k == SDLK_F4 || k == SDLK_F5 || k == SDLK_ESCAPE || k == SDLK_p ||
        k == SDLK_F11)
        deadline = 0;
    titles();
}
static void dispatch(SDL_Event *e) {
    switch (e->type) {
    case SDL_WINDOWEVENT:
        if (e->window.event == SDL_WINDOWEVENT_SIZE_CHANGED || e->window.event == SDL_WINDOWEVENT_RESTORED) {
            fullscreen = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0;
            SDL_GL_GetDrawableSize(window, &dw, &dh);
        }
        break;
    case SDL_QUIT:
        quit = true;
        break;
    case SDL_KEYDOWN:
        if (!e->key.repeat)
            hotkey(e->key.keysym.sym, e->key.keysym.mod);
        break;
    case SDL_DROPFILE: {
        const char *name = base(e->drop.file), *suffix = strrchr(name, '.');
        if (menu == 4 && (!SDL_strcasecmp(name, "mpr-17933.bin") || !SDL_strcasecmp(name, "sega_101.bin") ||
                          (focus == 39 && suffix &&
                           (!SDL_strcasecmp(suffix, ".bin") || !SDL_strcasecmp(suffix, ".rom") ||
                            !SDL_strcasecmp(suffix, ".bios")))))
            importFirmware(e->drop.file);
        else
            switchGame(e->drop.file);
        SDL_free(e->drop.file);
        break;
    }
    case SDL_MOUSEMOTION:
        if (menu)
            mouseMoved = true;
        break;
    case SDL_MOUSEBUTTONDOWN:
        if (menu && e->button.button == SDL_BUTTON_LEFT)
            click = true;
        break;
    case SDL_CONTROLLERBUTTONDOWN:
        if (playing && binding < 0 && e->cbutton.button == SDL_CONTROLLER_BUTTON_GUIDE)
            hotkey(SDLK_ESCAPE, 0);
        break;
    case SDL_JOYDEVICEADDED:
    case SDL_JOYDEVICEREMOVED:
        scanPads();
        break;
    case SDL_JOYBUTTONDOWN:
        bindKey(e->jbutton.which, e->jbutton.button);
        break;
    case SDL_JOYHATMOTION:
        if (e->jhat.hat < 8 && e->jhat.value && !(e->jhat.value & (e->jhat.value - 1)))
            bindKey(e->jhat.which, 384 + e->jhat.hat * 16 + e->jhat.value);
        break;
    case SDL_JOYAXISMOTION: {
        int a = e->jaxis.axis, v = e->jaxis.value;
        if (binding >= 0 && a < 64 && abs(v) > 24500 && abs(v - axisRest[a]) > 24500)
            bindKey(e->jaxis.which, 256 + a * 2 + (v > 0));
        break;
    }
    }
}
static void runFrame(void) {
    samples = 0;
    core.run();
    sampleTiming();
    if (fabs(av.timing.fps - fps) > .0001 || fabs(av.timing.sample_rate - rate) > .51) {
        if (recording) {
            stopCapture();
            say("Recording stopped because the game changed its video or audio rate");
        }
        region = core.get_region();
        if (strictLive && !validTiming()) {
            say("Out of range regional timing. Game stopped.");
            shutdownCore = true;
            return;
        }
        audioSetup();
        meter.start = 0;
        deadline = 0;
        titles();
    }
    if (output && samples && !testing) {
        if (SDL_GetQueuedAudioSize(output) > (unsigned)rate * 4 / 8)
            flushAudio();
        if (!SDL_GetQueuedAudioSize(output)) {
            static const int16_t silence[2048] = {0};
            SDL_QueueAudio(output, silence, sizeof silence);
        }
        SDL_QueueAudio(output, pcm, samples * 4);
    }
}
static double nowSeconds(void) { return (double)SDL_GetPerformanceCounter() / SDL_GetPerformanceFrequency(); }
static void pace(bool live) {
    double t = nowSeconds(), interval = live ? 1.0 / fps : 1.0 / 30;
    if (deadline < t - .12 || deadline > t + .2)
        deadline = t;
    deadline += interval;
    double delay = deadline - t;
    if (delay > .002)
        SDL_Delay((unsigned)((delay - .001) * 1000));
    while (nowSeconds() < deadline)
        SDL_Delay(0);
}
static int fail(const char *s) {
    if (logfile)
        fprintf(logfile, "%s: %s\n", s, SDL_GetError());
    if (!testing)
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "eX-dR1VE", s, window);
    return 1;
}
#ifdef TWIN_TEST
#ifdef ACCURACY_TEST
#include "profile_test.h"
#elif defined(SLOTS_TEST)
#include "slots_test.h"
#else
#include "test.h"
#endif
#endif
static int runApp(const char *arg) {
    SDL_SetMainReady();
#ifdef _WIN32
    SetProcessDPIAware();
#else
    signal(SIGPIPE, SIG_IGN);
#endif
    char *dir = SDL_GetBasePath();
    if (!dir)
        return fail("Cannot locate the application folder.");
    copystr(root, dir);
    SDL_free(dir);
#ifdef _WIN32
    wchar_t wdir[PATHLEN];
    if (!MultiByteToWideChar(CP_UTF8, 0, root, -1, wdir, PATHLEN) || !SetCurrentDirectoryW(wdir))
        return fail("Cannot enter the application folder.");
#else
    if (chdir(root) != 0)
        return fail("Cannot enter the application folder.");
#endif
    logfile = fopen("eX-dR1VE.log", "w");
    if (!logfile)
        return fail("Extract eX-dR1VE into a folder with write access.");
    setvbuf(logfile, NULL, _IOLBF, 0);
    mkdirLocal("BIOS");
    mkdirLocal("Saves");
    mkdirLocal("States");
    mkdirLocal("Captures");
    snprintf(bios, sizeof bios, "%sBIOS", root);
    snprintf(saves, sizeof saves, "%sSaves", root);
    settings(false);
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "0");
    SDL_SetHint(SDL_HINT_WINDOWS_DISABLE_THREAD_NAMING, "1");
    SDL_SetHint(SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS, "0");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_TIMER))
        return fail("SDL could not initialize video or input.");
    SDL_InitSubSystem(SDL_INIT_AUDIO);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    window = SDL_CreateWindow("eX-dR1VE 1.8", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 960, 720,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    SDL_GLContext context = window ? SDL_GL_CreateContext(window) : NULL;
    if (!context || !initGL())
        return fail("OpenGL 3.0 with desktop compatibility is required. Check your graphics driver.");
    SDL_SetWindowMinimumSize(window, 640, 480);
#ifdef _WIN32
    SDL_SysWMinfo wm;
    SDL_VERSION(&wm.version);
    if (SDL_GetWindowWMInfo(window, &wm)) {
        for (int i = 0; i < 2; i++) {
            int side = GetSystemMetrics(i ? SM_CXICON : SM_CXSMICON);
            HICON ico = (HICON)LoadImageW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(1), IMAGE_ICON, side, side,
                                          LR_SHARED);
            if (ico) {
                HWND hwnd = wm.info.win.window;
                SetClassLongPtrW(hwnd, i ? GCLP_HICON : GCLP_HICONSM, (LONG_PTR)ico);
                SendMessageW(hwnd, WM_SETICON, i ? ICON_BIG : ICON_SMALL, (LPARAM)ico);
            }
        }
    }
#endif
    if (!initMenu())
        return fail("Unable to initialize the pixel art menu.");
    SDL_GL_SetSwapInterval(0);
    scanPads();
    titles();
    heldPad = ~0u;
    if (!quit && arg && *arg)
        switchGame(arg);
#ifdef TWIN_TEST
    int result = exercise();
#else
    int result = 0;
#endif
    int previous = -1;
    while (!quit) {
        SDL_Event e;
        if (binding >= 0)
            heldPad = ~0u;
        while (SDL_PollEvent(&e))
            dispatch(&e);
        if (quit)
            break;
        if (previous != menu) {
            SDL_ShowCursor(menu ? SDL_ENABLE : SDL_DISABLE);
            previous = menu;
        }
        if (menu) {
            int x, y, w, h;
            SDL_GetMouseState(&x, &y);
            SDL_GetWindowSize(window, &w, &h);
            int vw = SDL_max(1, SDL_min(w, h * 4 / 3)), vh = SDL_max(1, SDL_min(h, w * 3 / 4));
            mx = 320.f * (x - (w - vw) / 2) / vw;
            my = 240.f * (y - (h - vh) / 2) / vh;
        }
        pollPads();
        if (menu)
            gamepadMenu();
        else
            heldPad = ~0u;
        bool live = playing && !paused && !menu;
        if (live)
            runFrame();
        else
            meter.start = 0;
        if (shutdownCore) {
            stopCapture();
            unload();
            menu = 1;
            live = false;
            titles();
        }
        if (!menu || menu == 7)
            render(live);
        else
            SDL_GL_GetDrawableSize(window, &dw, &dh);
        drawUI();
        SDL_GL_SwapWindow(window);
        if (action) {
            int a = action;
            action = 0;
            uiAction(a);
        }
        pace(live);
    }
    stopCapture();
    unload();
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    fclose(logfile);
    return result;
}
#ifdef _WIN32
int WINAPI WinMain(HINSTANCE current, HINSTANCE prior, LPSTR cmd, int show) {
    int count = 0;
    LPWSTR *args = CommandLineToArgvW(GetCommandLineW(), &count);
    char arg[PATHLEN] = {0};
    if (args && count > 1) {
        wchar_t absolute[PATHLEN];
        DWORD n = GetFullPathNameW(args[1], PATHLEN, absolute, NULL);
        if (n && n < PATHLEN)
            WideCharToMultiByte(CP_UTF8, 0, absolute, -1, arg, sizeof arg, NULL, NULL);
    }
    if (args)
        LocalFree(args);
    return runApp(arg);
}
#else
int main(int argc, char **argv) {
    char absolute[PATHLEN] = {0};
    if (argc > 1 && !realpath(argv[1], absolute))
        return 2;
    return runApp(absolute);
}
#endif
