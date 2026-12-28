/* Normalise each pad to Sega labels before mapping to the selected core. */
enum { UP, DOWN, LEFT, RIGHT, BTN_A, BTN_B, BTN_C, BTN_X, BTN_Y, BTN_Z, TL, TR, START, MODE, NKEYS };
static const char *labels[] = {"Up", "Down", "Left", "Right", "A", "B",     "C",
                               "X",  "Y",    "Z",    "L",     "R", "Start", "Mode"};
static int keyboard[] = {SDL_SCANCODE_UP,     SDL_SCANCODE_DOWN,  SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT,
                         SDL_SCANCODE_Z,      SDL_SCANCODE_X,     SDL_SCANCODE_C,    SDL_SCANCODE_A,
                         SDL_SCANCODE_S,      SDL_SCANCODE_D,     SDL_SCANCODE_Q,    SDL_SCANCODE_E,
                         SDL_SCANCODE_RETURN, SDL_SCANCODE_RSHIFT};
typedef struct {
    SDL_GameController *controller;
    SDL_Joystick *js;
    int map[NKEYS];
    char config[70];
} Pad;
static Pad pads[2];
static int binding = -1, whichPad, draft[NKEYS], keys[2][NKEYS];
static unsigned masks[2];
static void scanPads(void) {
    for (int i = 0; i < 2; i++) {
        Pad *p = &pads[i];
        if (!p->js || SDL_JoystickGetAttached(p->js))
            continue;
        if (whichPad == i)
            binding = -1;
        if (p->controller)
            SDL_GameControllerClose(p->controller);
        else
            SDL_JoystickClose(p->js);
        memset(p, 0, sizeof *p);
        say("Gamepad %d disconnected", i + 1);
        padNotice = true;
    }
    for (int j = 0; j < SDL_NumJoysticks(); j++) {
        int slot = -1, found = 0;
        for (int i = 1; i >= 0; i--) {
            if (!pads[i].js)
                slot = i;
            else if (SDL_JoystickInstanceID(pads[i].js) == SDL_JoystickGetDeviceInstanceID(j))
                found = 1;
        }
        if (found || slot < 0)
            continue;
        Pad *p = &pads[slot];
        if (SDL_IsGameController(j))
            p->controller = SDL_GameControllerOpen(j);
        p->js = p->controller ? SDL_GameControllerGetJoystick(p->controller) : SDL_JoystickOpen(j);
        if (!p->js)
            continue;
        char guid[40];
        SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(p->js), guid, sizeof guid);
        snprintf(p->config, sizeof p->config, "Pad-%s.cfg", guid);
        FILE *f = fopen(p->config, "r");
        for (int k = 0; k < NKEYS; k++) {
            int code = -1;
            if (!f || fscanf(f, "%d", &code) != 1 || code < -1 || code > 511)
                code = -1;
            p->map[k] = code;
        }
        if (f)
            fclose(f);
        say("Gamepad %d connected", slot + 1);
        padNotice = true;
    }
}
/* One physical gesture can send hat, axis and button events. Arm only
   after the selected controller has returned to rest for two polls. */
static bool waitingForRelease;
static Uint64 neutralSince;
static int axisRest[64];
static void requireRelease(void) {
    waitingForRelease = true;
    neutralSince = 0;
}
static void beginRemap(int i) {
    whichPad = i;
    binding = 0;
    requireRelease();
    SDL_Joystick *js = pads[i].js;
    memset(axisRest, 0, sizeof axisRest);
    for (int a = 0; a < SDL_min(SDL_JoystickNumAxes(js), 64); a++) {
        Sint16 v = 0;
        /* Some triggers start at the negative endpoint, not center. */
        if (SDL_JoystickGetAxisInitialState(js, a, &v) && v < -30000)
            axisRest[a] = -32768;
    }
    if (pads[i].controller) {
        for (int k = SDL_CONTROLLER_AXIS_LEFTX; k <= SDL_CONTROLLER_AXIS_TRIGGERRIGHT; k++) {
            SDL_GameControllerButtonBind b =
                SDL_GameControllerGetBindForAxis(pads[i].controller, (SDL_GameControllerAxis)k);
            if (b.bindType == SDL_CONTROLLER_BINDTYPE_AXIS && (unsigned)b.value.axis < 64) {
                int a = b.value.axis;
                if (k < SDL_CONTROLLER_AXIS_TRIGGERLEFT)
                    axisRest[a] = 0;
                else if (SDL_JoystickGetAxis(js, a) < -30000)
                    axisRest[a] = -32768;
            }
        }
    }
}
static bool remapNeutral(SDL_Joystick *js) {
    for (int i = 0; i < SDL_JoystickNumButtons(js); i++)
        if (SDL_JoystickGetButton(js, i))
            return false;
    for (int i = 0; i < SDL_JoystickNumHats(js); i++)
        if (SDL_JoystickGetHat(js, i) != SDL_HAT_CENTERED)
            return false;
    for (int i = 0; i < SDL_min(SDL_JoystickNumAxes(js), 64); i++)
        if (abs((int)SDL_JoystickGetAxis(js, i) - axisRest[i]) > 11000)
            return false;
    return true;
}
static void updateRemap(Uint64 now) {
    if (binding < 0 || !waitingForRelease)
        return;
    SDL_Joystick *js = pads[whichPad].js;
    if (!js || !SDL_JoystickGetAttached(js)) {
        binding = -1;
        return;
    }
    if (!remapNeutral(js)) {
        neutralSince = 0;
        return;
    }
    if (!neutralSince)
        neutralSince = now;
    else if (now - neutralSince >= 55)
        waitingForRelease = false;
}

static void bindKey(int id, int code) {
    if (binding < 0 || !pads[whichPad].js || SDL_JoystickInstanceID(pads[whichPad].js) != id)
        return;
    if (code >= 0 && waitingForRelease) {
        neutralSince = 0;
        return;
    }
    draft[binding++] = code;
    requireRelease();
    if (binding < NKEYS)
        return;
    binding = -1;
    Pad *p = &pads[whichPad];
    memcpy(p->map, draft, sizeof draft);
    FILE *f = fopen(p->config, "w");
    if (!f) {
        say("Bindings active for this session only");
        return;
    }
    for (int k = 0; k < NKEYS; k++)
        fprintf(f, "%d ", draft[k]);
    fclose(f);
    say("Pad %d mapping saved", whichPad + 1);
}
static int button(Pad *p, int k) {
    if (!p->js)
        return 0;
    int code = p->map[k];
    if (code >= 384)
        return !!(SDL_JoystickGetHat(p->js, (code - 384) / 16) & (code & 15));
    if (code >= 256) {
        int value = SDL_JoystickGetAxis(p->js, (code - 256) / 2);
        return code % 2 ? value > 16000 : value < -16000;
    }
    if (code >= 0)
        return SDL_JoystickGetButton(p->js, code);
    if (p->controller) {
        const int m[] = {11, 12, 13, 14, 2, 0, 1, 9, 3, 10, -1, -1, 6, 4};
        if (k == TL || k == TR)
            return SDL_GameControllerGetAxis(p->controller, k == TL
                                                                ? SDL_CONTROLLER_AXIS_TRIGGERLEFT
                                                                : SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 14500;
        if (SDL_GameControllerGetButton(p->controller, m[k]))
            return 1;
        if (k >= 4)
            return 0;
        int v = SDL_GameControllerGetAxis(p->controller,
                                          k < 2 ? SDL_CONTROLLER_AXIS_LEFTY : SDL_CONTROLLER_AXIS_LEFTX);
        return k % 2 ? v > 15000 : v < -15000;
    }
    if (k < 4) {
        const int hats[] = {1, 4, 8, 2};
        int v = SDL_JoystickGetAxis(p->js, k < 2 ? 1 : 0);
        return (SDL_JoystickGetHat(p->js, 0) & hats[k]) || (k % 2 ? v > 15000 : v < -15000);
    }
    const int raw[] = {0, 1, 2, 3, 4, 5, 6, 7, 9, 8};
    return SDL_JoystickGetButton(p->js, raw[k - 4]);
}
/* Release menu buttons before forwarding them to a running game. */
static bool menuHeld[2][NKEYS];
static void pollPads(void) {
    if (binding >= 0)
        updateRemap(SDL_GetTicks64());
    const Uint8 *kb = SDL_GetKeyboardState(NULL);
    for (int i = 0; i < 2; i++) {
        const int md[] = {4, 5, 6, 7, 1, 0, 8, 10, 9, 11, -1, -1, 3, 2};
        const int ss[] = {4, 5, 6, 7, 0, 8, 11, 1, 9, 10, 12, 13, 3, -1};
        const int *map = systemId ? ss : md;
        masks[i] = 0;
        for (int k = 0; k < NKEYS; k++) {
            keys[i][k] = button(&pads[i], k) || (!i && kb[keyboard[k]]);
            if (menu || !keys[i][k])
                menuHeld[i][k] = menu && keys[i][k];
            if (keys[i][k] && !menuHeld[i][k] && map[k] >= 0)
                masks[i] |= 1u << map[k];
        }
        if ((masks[i] & 48) == 48)
            masks[i] &= ~48u;
        if ((masks[i] & 192) == 192)
            masks[i] &= ~192u;
    }
}
static void inputPoll(void) {}
static int16_t inputRead(unsigned port, unsigned device, unsigned index, unsigned id) {
    if (port > 1 || device != RETRO_DEVICE_JOYPAD || index)
        return 0;
    if (id == RETRO_DEVICE_ID_JOYPAD_MASK)
        return (int16_t)masks[port];
    return id < 16 ? (masks[port] >> id) & 1 : 0;
}
