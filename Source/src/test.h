/* Build with -DTWIN_TEST on Linux. Pass one game image per process. */
static void snapshot(int id) {
    char name[64];
    snprintf(name, sizeof name, "Screen%d.rgb", id);
    unsigned char *data = malloc(960 * 720 * 3);
    glReadPixels(0, 0, 960, 720, GL_RGB, GL_UNSIGNED_BYTE, data);
    FILE *f = fopen(name, "wb");
    fwrite(data, 1, 960 * 720 * 3, f);
    fclose(f);
    free(data);
}
static void keyTest(int k) {
    SDL_Event e = {0};
    e.type = SDL_KEYDOWN;
    e.key.keysym.sym = k;
    dispatch(&e);
}
static int stateTests(void) {
    // Use disposable slot paths in the dedicated test folder.
    int problems = 0;
    unsigned hashes[35] = {0};
    keyTest(SDLK_F7);
    if (slot != 2)
        problems++;
    char oldPath[256];
    copystr(oldPath, slotPath);
    keyTest(SDLK_F6);
    if (strncmp(notice, "Saved slot 02", 13))
        return 1;
    keyTest(SDLK_F9);
    expires = 0;
    drawUI();
    snapshot(5);
    if (menu != 5 || !tiles[2].filled || focus != 62)
        problems++;
    keyTest(SDLK_RIGHT);
    if (slot != 3 || focus != 63)
        problems++;
    hotkey(SDLK_F7, KMOD_SHIFT);
    if (slot != 2 || focus != 62)
        problems++;
    keyTest(SDLK_F9);
    masks[0] = 1u << 7;
    for (int i = 0; i < 35; i++) {
        runFrame();
        hashes[i] = SDL_crc32(0, pixels, frameH * pitchBytes);
    }
    keyTest(SDLK_F7);
    if (slot != 3 || !strcmp(slotPath, oldPath))
        problems++;
    keyTest(SDLK_F6);
    if (strncmp(notice, "Saved slot 03", 13))
        problems++;
    if (sessionOnly) {
        ramSlots[slot].data[ramSlots[slot].length - 1] ^= 1;
    }
    FILE *f = sessionOnly ? NULL : fopen(slotPath, "r+b");
    if (f) {
        fseek(f, -1, SEEK_END);
        int a = fgetc(f);
        fseek(f, -1, SEEK_END);
        fputc(a ^ 1, f);
        fclose(f);
    }
    if (stateLoad())
        problems++;
    if (!sessionOnly)
        remove(slotPath);
    selectSlot(-1);
    keyTest(SDLK_F8);
    if (strncmp(notice, "Loaded slot 02", 14))
        problems++;
    int matches = 0;
    for (int i = 0; i < 35; i++) {
        runFrame();
        if (hashes[i] == SDL_crc32(0, pixels, frameH * pitchBytes))
            matches++;
    }
    logcb(RETRO_LOG_INFO, "Replay after state load: %d/35 frame matches, tests failed %d\n", matches,
          problems);
    if (!matches)
        problems++;
    char loaded[PATHLEN];
    copystr(loaded, game);
    switchGame(loaded);
    if (!playing)
        return 1;
    selectSlot(1);
    for (int i = 0; i < 10; i++)
        runFrame();
    if (sessionOnly) {
        if (stateLoad() || strcmp(slotInfo, "EMPTY"))
            problems++;
        logcb(RETRO_LOG_INFO, "Session-only slots cleared on reopen: %s\n", slotInfo);
        return problems;
    }
    if (!stateLoad())
        return 1;
    int reboot = 0;
    masks[0] = 1u << 7;
    for (int i = 0; i < 35; i++) {
        runFrame();
        if (hashes[i] == SDL_crc32(0, pixels, frameH * pitchBytes))
            reboot++;
    }
    logcb(RETRO_LOG_INFO, "Replay after reopen: %d/35 frame matches\n", reboot);
    if (!reboot)
        problems++;
    return problems;
}

static int remapTests(void) {
    int problems = 0;
    int index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, 15, 1);
    scanPads();
    SDL_Joystick *js = pads[0].js;
    if (index < 0 || !js)
        return 1;
    int id = SDL_JoystickInstanceID(js);
    SDL_JoystickSetVirtualButton(js, 6, 1);
    SDL_JoystickUpdate();
    menu = 3;
    uiAction(40);
    updateRemap(100);
    updateRemap(200);
    bindKey(id, 6);
    if (binding != 0 || !waitingForRelease)
        problems++;
    SDL_JoystickSetVirtualButton(js, 6, 0);
    SDL_JoystickUpdate();
    updateRemap(300);
    updateRemap(350);
    if (!waitingForRelease)
        problems++;
    updateRemap(355);
    if (waitingForRelease)
        problems++;
    bindKey(id + 1, 4);
    if (binding)
        problems++;
    SDL_JoystickSetVirtualButton(js, 0, 1);
    SDL_JoystickUpdate();
    SDL_Event b = {.type = SDL_JOYBUTTONDOWN};
    b.jbutton.which = id;
    b.jbutton.button = 0;
    for (int k = 0; k < 200; k++) {
        dispatch(&b);
        updateRemap(400 + 10 * k);
    }
    SDL_JoystickSetVirtualHat(js, 0, SDL_HAT_UP);
    SDL_JoystickSetVirtualButton(js, 0, 0);
    SDL_JoystickUpdate();
    SDL_Event hat = {.type = SDL_JOYHATMOTION};
    hat.jhat.which = id;
    hat.jhat.value = SDL_HAT_UP;
    updateRemap(2500);
    updateRemap(2700);
    dispatch(&hat);
    if (binding != 1 || draft[0] != 0 || !waitingForRelease)
        problems++;
    SDL_JoystickSetVirtualHat(js, 0, SDL_HAT_CENTERED);
    SDL_JoystickUpdate();
    updateRemap(2800);
    updateRemap(2900);
    hat.jhat.value = SDL_HAT_RIGHTUP;
    dispatch(&hat);
    if (binding != 1)
        problems++;
    hat.jhat.value = SDL_HAT_UP;
    dispatch(&hat);
    if (binding != 2 || draft[1] != 385)
        problems++;
    updateRemap(3000);
    updateRemap(3100);
    SDL_Event axis = {.type = SDL_JOYAXISMOTION};
    axis.jaxis.which = id;
    for (int i = 0; i < 60; i++) {
        axis.jaxis.value = 26000 + i * 80;
        SDL_JoystickSetVirtualAxis(js, 0, axis.jaxis.value);
        SDL_JoystickUpdate();
        dispatch(&axis);
        updateRemap(3200 + 20 * i);
    }
    if (binding != 3 || draft[2] != 257 || !waitingForRelease)
        problems++;
    SDL_JoystickSetVirtualAxis(js, 0, 900);
    SDL_JoystickUpdate();
    updateRemap(4500);
    updateRemap(4600);
    dispatch(&b);
    if (binding != 4 || draft[3] != 0)
        problems++;
    keyTest(SDLK_ESCAPE);
    SDL_JoystickDetachVirtual(index);
    scanPads();
    if (binding >= 0 || pads[0].js)
        problems++;
    fprintf(stderr, "Remap errors = %d\n", problems);
    return problems;
}
static int displayTests(void) {
    int errors = 0;
    int pad = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, 15, 1);
    scanPads();
    menu = 1;
    focus = 11;
    drawUI();
    snapshot(18);
    if (!padNotice || !strstr(notice, "connected")) errors++;
    SDL_JoystickDetachVirtual(pad);
    scanPads();
    expires = 0;
    keyTest(SDLK_F4);
    drawUI();
    if (menu != 2 || focus != displayFocus()) errors++;
    const int centers[] = {55, 118, 176, 235, 281};
    for (int i = 0; i <= COUNT(crtNames); i++) {
        mx = centers[i];
        my = 68;
        click = true;
        drawUI();
        if (action != CRT_FIRST + i) errors++;
        uiAction(action);
        action = 0;
        drawUI();
        snapshot(20 + i);
        if (displayFocus() != CRT_FIRST + i) errors++;
        crt = crtStyle = 0;
        settings(false);
        if (displayFocus() != CRT_FIRST + i || crtStyle != SDL_min(i, COUNT(crtNames)-1)) errors++;
    }
    keyTest(SDLK_F3);
    if (!crt || crtStyle != 3) errors++;
    for (int i = 0; i < COUNT(crtNames); i++) {
        hotkey(SDLK_F3, KMOD_SHIFT);
        if (!crt || crtStyle != i || focus != displayFocus()) errors++;
    }
    uiAction(36);
    keyTest(SDLK_ESCAPE);
    drawUI();
    if (crtStyle || !crt || menu != 1) errors++;
    fprintf(stderr, "Display errors = %d\n", errors);
    return errors;
}
#ifdef CRT_GAME_TEST
static int gameDisplayTest(void) {
    menu = 0;
    for (int j = 0; j < 1400; j++) {
        keys[0][START] = j % 135 < 3;
        keys[0][RIGHT] = j > 750;
        keys[0][BTN_A] = j > 850 && j%45 < 4;
        masks[0] = (keys[0][START] << RETRO_DEVICE_ID_JOYPAD_START) |
                   (keys[0][RIGHT] << RETRO_DEVICE_ID_JOYPAD_RIGHT) |
                   (keys[0][BTN_A] << RETRO_DEVICE_ID_JOYPAD_A);
        runFrame();
        if (j == 440 || j == 860 || j == 1399) {
            for (int i = 0; i < COUNT(crtNames); i++) {
                uiAction(CRT_FIRST + i);
                render(false);
                snapshot(j * 10 + i);
            }
        }
    }
    keyTest(SDLK_ESCAPE);
    render(false);
    drawUI();
    snapshot(19);
    if (menu != 7) return 1;
    keyTest(SDLK_ESCAPE);
    if (menu != 0) return 2;
    keyTest(SDLK_F5);
    if (!recording) return 3;
    for (int i = 0; i < 40; i++) {
        if (i%10 == 0) hotkey(SDLK_F3, KMOD_SHIFT);
        runFrame();
        render(true);
    }
    keyTest(SDLK_F5);
    return glGetError() || recording || strncmp(notice, "Saved ", 6);
}
#endif
static int exercise(void) {
    testing = true;
    quit = true;
#ifdef CRT_GAME_TEST
    if (playing) return gameDisplayTest();
#endif
    int problems = 0;
    if (!playing) {
        dw = 960;
        dh = 720;
        expires = 0;
        for (menu = 1; menu <= 4; menu++) {
            drawUI();
            snapshot(menu);
        }
        menu = 1;
        drawUI();
        keyTest(SDLK_RIGHT);
        if (focus != 12)
            problems++;
        keyTest(SDLK_RETURN);
        if (action != 12)
            problems++;
        action = 0;
        keyTest(SDLK_DOWN);
        if (focus != 6)
            problems++;
        keyTest(SDLK_RETURN);
        uiAction(action);
        action = 0;
        drawUI();
        if (menu != 4)
            problems++;
        keyTest(SDLK_ESCAPE);
        drawUI();
        if (menu != 1)
            problems++;
        mx = 42;
        my = 173;
        click = true;
        drawUI();
        if (action != 2)
            problems++;
        action = 0;
        for (int i = 0; i < 12; i++) {
            mx = 9 + 80 * (i / 3);
            my = 211 + 10 * (i % 3);
            click = true;
            drawUI();
            if (action != 100 + i)
                problems++;
            action = 0;
        }
        problems += displayTests();
        keyTest(SDLK_F3);
        expires = 0;
        drawUI();
        snapshot(11);
        keyTest(SDLK_F3);
        expires = 0;
        drawUI();
        snapshot(12);
        if (glGetError() != GL_NO_ERROR)
            problems++;
        int w, h;
        SDL_GetWindowSize(window, &w, &h);
        keyTest(SDLK_F11);
        fprintf(stderr, "Fullscreen %d flags %x output %dx%d\n", fullscreen, SDL_GetWindowFlags(window), dw,
                dh);
        if (!fullscreen || !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN))
            problems++;
        hotkey(SDLK_RETURN, KMOD_ALT);
        if (fullscreen || w != dw || h != dh)
            problems++;
        quit = false;
        mx = 286;
        my = 172;
        click = true;
        drawUI();
        if (action != 56)
            problems++;
        uiAction(action);
        action = 0;
        if (!quit)
            problems++;
        quit = true;
        problems += remapTests();
        fprintf(stderr, "Menu input errors = %d\n", problems);
        return problems;
    }
    int index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, 15, 1);
    int second = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, 15, 1);
    scanPads();
    if (!pads[0].js || !pads[1].js)
        return 5;
    SDL_JoystickSetVirtualButton(pads[0].js, SDL_CONTROLLER_BUTTON_A, 1);
    SDL_JoystickSetVirtualButton(pads[1].js, SDL_CONTROLLER_BUTTON_X, 1);
    SDL_JoystickUpdate();
    pollPads();
    logcb(RETRO_LOG_INFO, "Virtual P1 B, P2 A: %u,%u\n", masks[0], masks[1]);
    if (!keys[0][BTN_B] || !keys[1][BTN_A])
        problems++;
    SDL_JoystickSetVirtualButton(pads[0].js, SDL_CONTROLLER_BUTTON_A, 0);
    SDL_JoystickSetVirtualButton(pads[1].js, SDL_CONTROLLER_BUTTON_X, 0);
    dw = 960;
    dh = 720;
    expires = 0;
    menu = 1;
    drawUI();
    if (focus != 4)
        problems++;
    SDL_JoystickUpdate();
    gamepadMenu();
    SDL_JoystickSetVirtualButton(pads[0].js, SDL_CONTROLLER_BUTTON_DPAD_DOWN, 1);
    SDL_JoystickUpdate();
    gamepadMenu();
    if (focus != (systemId ? 12 : 11))
        problems++;
    SDL_JoystickSetVirtualButton(pads[0].js, SDL_CONTROLLER_BUTTON_DPAD_DOWN, 0);
    SDL_JoystickSetVirtualButton(pads[0].js, SDL_CONTROLLER_BUTTON_START, 1);
    SDL_JoystickUpdate();
    gamepadMenu();
    if (action != (systemId ? 12 : 11))
        problems++;
    action = 0;
    SDL_JoystickSetVirtualButton(pads[0].js, SDL_CONTROLLER_BUTTON_START, 0);
    SDL_JoystickUpdate();
    gamepadMenu();
    for (menu = 1; menu <= 3; menu++) {
        drawUI();
        snapshot(menu);
    }
    menu = 0;
    int peak = 0;
    unsigned first = 0;
    bool shooter = SDL_strcasecmp(base(game), "MANTIDAE.cue") == 0;
    for (int j = 0; j < 1090; j++) {
        SDL_JoystickSetVirtualButton(pads[0].js, SDL_CONTROLLER_BUTTON_START,
                                     (!shooter && (j == 294 || j == 295)) || j == 425 || j == 426);
        SDL_JoystickSetVirtualButton(pads[0].js, SDL_CONTROLLER_BUTTON_X,
                                     shooter ? j > 500 : j > 700 && j % 27 < 5);
        SDL_JoystickSetVirtualAxis(pads[0].js, SDL_CONTROLLER_AXIS_LEFTX, j > 710 && j < 975 ? 28000 : 0);
        SDL_JoystickUpdate();
        pollPads();
        if (j == 730) {
            keyTest(SDLK_ESCAPE);
            render(false);
            drawUI();
            if (menu != 7 || focus != 4)
                problems++;
            for (int i = 0; i < 4; i++)
                keyTest(SDLK_DOWN);
            keyTest(SDLK_RETURN);
            if (action != 8)
                problems++;
            drawUI();
            snapshot(9);
            uiAction(action);
            action = 0;
            if (menu || paused || !recording)
                return 12;
        }
        if (j == 900) {
            keyTest(SDLK_ESCAPE);
            render(false);
            drawUI();
            snapshot(8);
            if (menu != 7 || focus != 8 || rec.frames != 170)
                problems++;
            keyTest(SDLK_ESCAPE);
            if (menu || !recording || rec.frames != 170)
                problems++;
        }
        if (j == 795) {
            keyTest(SDLK_F1);
            long long before = rec.frames;
            drawUI();
            keyTest(SDLK_F1);
            if (rec.frames != before || menu || !recording)
                problems++;
        }
        runFrame();
        if (j >= 730) {
            for (int k = 0; k < samples * 2; k++)
                if (abs(pcm[k]) > peak)
                    peak = abs(pcm[k]);
            if (j == 730)
                first = SDL_crc32(0, pixels, pitchBytes * frameH);
            render(true);
            drawUI();
            if (j == 910)
                snapshot(4);
            SDL_GL_SwapWindow(window);
        }
    }
    if (!recording || rec.frames != 360 || !peak || first == SDL_crc32(0, pixels, pitchBytes * frameH))
        problems++;
    keyTest(SDLK_ESCAPE);
    render(false);
    drawUI();
    if (focus != 8 || menu != 7)
        problems++;
    mx = 154;
    my = 139;
    click = true;
    drawUI();
    if (action != 8)
        problems++;
    uiAction(action);
    action = 0;
    if (recording || strncmp(notice, "Saved ", 6))
        problems++;
    keyTest(SDLK_ESCAPE);
    keyTest(SDLK_F3);
    render(false);
    keyTest(SDLK_F3);
    problems += stateTests();
    keyTest(SDLK_ESCAPE);
    render(false);
    drawUI();
    snapshot(7);
    keyTest(SDLK_DOWN);
    keyTest(SDLK_RETURN);
    if (action != 52)
        problems++;
    uiAction(action);
    action = 0;
    if (menu != 7 || strncmp(notice, "Saved slot", 10))
        problems++;
    keyTest(SDLK_DOWN);
    keyTest(SDLK_RETURN);
    if (action != 53)
        problems++;
    uiAction(action);
    action = 0;
    if (menu || strncmp(notice, "Loaded slot", 11))
        problems++;
    keyTest(SDLK_ESCAPE);
    render(false);
    drawUI();
    uiAction(7);
    drawUI();
    keyTest(SDLK_ESCAPE);
    if (menu != 7)
        problems++;
    keyTest(SDLK_ESCAPE);
    keyTest(SDLK_F5);
    if (!recording)
        return 14;
    for (int j = 0; j < 20; j++) {
        runFrame();
        render(true);
    }
    quit = false;
    keyTest(SDLK_ESCAPE);
    drawUI();
    focus = 1;
    nav(DOWN);
    nav(START);
    if (action != 56)
        problems++;
    uiAction(action);
    action = 0;
    drawUI();
    snapshot(13);
    if (quit || !confirmExit || focus != 57)
        problems++;
    keyTest(SDLK_ESCAPE);
    if (quit || confirmExit || menu != 7 || focus != 56)
        problems++;
    nav(START);
    uiAction(action);
    action = 0;
    nav(RIGHT);
    nav(START);
    uiAction(action);
    action = 0;
    if (!quit || !recording)
        problems++;
    quit = true;
    SDL_JoystickDetachVirtual(second);
    SDL_JoystickDetachVirtual(index);
    scanPads();
    if (pads[0].js || pads[1].js || glGetError() != GL_NO_ERROR)
        problems++;
    logcb(RETRO_LOG_INFO, "TEST signal peak=%d errors=%d\n", peak, problems);
    return problems;
}
