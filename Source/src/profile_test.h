/* Disposable Linux test directory only. This harness never supplies a BIOS.
   Test setup should point TEST_DISC at an absolute CUE filename. */
#define REQUIRE(expr)                                                                                        \
    do {                                                                                                     \
        if (!(expr)) {                                                                                       \
            fprintf(stderr, "FAIL line %d: %s (%s)\n", __LINE__, #expr, notice);                             \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)
static bool fixture(const char *file, const void *ptr, size_t n) {
    FILE *f = fopen(file, "wb");
    if (!f)
        return false;
    bool ok = fwrite(ptr, 1, n, f) == n;
    return !fclose(f) && ok;
}
static void snapUI(int n) {
    dw = 960;
    dh = 720;
    expires = 0;
    drawUI();
    FILE *file = fopen(n == 1 ? "Hardware.ppm" : n == 2 ? "Timing.ppm" : "Pending.ppm", "wb");
    if (!file)
        return;
    static Uint8 px[720][960 * 3];
    glReadPixels(0, 0, 960, 720, GL_RGB, GL_UNSIGNED_BYTE, px);
    fprintf(file, "P6\n960 720\n255\n");
    for (int y = 719; y >= 0; y--)
        fwrite(px[y], 1, sizeof px[y], file);
    fclose(file);
}
static int exercise(void) {
    testing = true;
    quit = true;
    const char *disc = getenv("TEST_DISC");
    REQUIRE(disc && *disc == '/' && exists(disc));
    REQUIRE(!playing && !exists("Display.cfg") && !exists("Bus.bin") && !exists(biosFiles[0]) &&
            !exists(biosFiles[1]));
    REQUIRE(fixture("Display.cfg", "1 80 80 43 2 6\n", 15));
    settings(false);
    REQUIRE(!accuracy && preferred == 2);
    uiAction(6);
    menuLayout();
    REQUIRE(menu == 4 && focus == 28);
    nav(RIGHT);
    nav(START);
    REQUIRE(action == 29);
    uiAction(action);
    action = 0;
    accuracy = false;
    settings(false);
    REQUIRE(accuracy && preferred == 2);
    snapUI(1);
    REQUIRE(indexOf(22) < 0 && indexOf(24) >= 0);
    nav(DOWN);
    REQUIRE(focus == 25 || focus == 24);
    nav(DOWN);
    REQUIRE(focus == 37);
    uiAction(37);
    menuLayout();
    REQUIRE(menu == 6);
    hotkey(SDLK_ESCAPE, 0);
    menuLayout();
    REQUIRE(menu == 4 && focus == 37);
    REQUIRE(!openGame(disc) && !playing && !module && strstr(notice, "BIOS"));
    REQUIRE(!boot(2) && !module);
    REQUIRE(!strictMedia("test.iso", ".iso", true));
    static Uint8 blank[524288];
    REQUIRE(indexOf(39) >= 0);
    REQUIRE(fixture("invalid.rom", blank, sizeof blank));
    REQUIRE(!importFirmware("invalid.rom") && !exists(biosFiles[0]) && !exists(biosFiles[1]));
    REQUIRE(fixture("short.rom", blank, 128) && !importFirmware("short.rom"));
    REQUIRE(!importFirmware("absent.rom"));
    /* Exercise the disk-copy operation with synthetic bytes and a disposable
       destination. No firmware ID or validation rule is changed here. */
    REQUIRE(storeFirmware("BIOS/test.tmp", blank));
    blank[0] = 1;
    REQUIRE(!storeFirmware("BIOS/test.tmp", blank));
    blank[0] = 0;
    size_t written = 0;
    void *testData = SDL_LoadFile("BIOS/test.tmp", &written);
    REQUIRE(testData && written == sizeof blank && !memcmp(blank, testData, sizeof blank));
    SDL_free(testData);
    REQUIRE(remove("BIOS/test.tmp") == 0 && remove("short.rom") == 0 && remove("invalid.rom") == 0);
    REQUIRE(fixture(biosFiles[0], blank, sizeof blank));
    REQUIRE(!openGame(disc) && !module && biosState[0] == INVALID_DUMP);
    REQUIRE(remove(biosFiles[0]) == 0);
    REQUIRE(fixture(biosFiles[1], blank, 4096));
    REQUIRE(!openGame(disc) && !module && biosState[1] == INVALID_DUMP);
    REQUIRE(remove(biosFiles[1]) == 0);
    Uint8 md[16];
    REQUIRE(digestID((const Uint8 *)"abc", 3, md));
    REQUIRE(md[0] == 0x90 && md[15] == 0x72);
    /* Exercise the underlying core's missing-firmware failure and full option
       negotiation separately from the launcher's early refusal. */
    copystr(game, disc);
    REQUIRE(!boot(1) && !module && !playing);
    for (Rule *r = ssRules; r->key; r++)
        REQUIRE(r->supported && r->requested);
    fprintf(stderr, "Beetle negotiation and BIOS tests passed\n");
    REQUIRE(!offered("enabled|disabledX", "disabled"));
    REQUIRE(offered("enabled|disabled", "disabled"));
    /* Minimal 68k diagnostic. Write AAAA to work RAM, attempt a write
       to unmapped $B00000, then write BBBB. With strict bus behaviour
       the CPU should halt before the second work RAM write. */
    Uint8 rom[32768] = {0};
    Uint8 vectors[] = {0x00, 0xff, 0xff, 0x00, 0, 0, 2, 0};
    Uint8 instructions[] = {0x33, 0xfc, 0xaa, 0xaa, 0,    0xff, 0x01, 0x00, 0x33, 0xfc, 0x00, 0x00, 0,
                            0xb0, 0x00, 0x00, 0x33, 0xfc, 0xbb, 0xbb, 0,    0xff, 0x01, 0x00, 0x60, 0xfe};
    memcpy(rom, vectors, sizeof vectors);
    memset(rom + 256, ' ', 256);
    memcpy(rom + 256, "SEGA MEGA DRIVE ", 16);
    memcpy(rom + 512, instructions, sizeof instructions);
    for (int j = 0; j < 3; j++) {
        bool strict = j != 0, pal = j == 2;
        rom[0x1f0] = pal ? 'E' : 'U';
        REQUIRE(fixture("Bus.bin", rom, sizeof rom));
        uiAction(strict ? 29 : 28);
        switchGame("Bus.bin");
        REQUIRE(playing && strictLive == strict && region == (unsigned)pal && workBytes == 65536);
        for (int i = 0; i < 8; i++)
            runFrame();
        Uint8 *ram = core.get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
        REQUIRE(ram);
        fprintf(stderr, "%s profile: %.6f fps, RAM marker %02X%02X\n", strict ? "Hardware" : "Standard", fps,
                ram[256], ram[257]);
        REQUIRE(ram[256] == (strict ? 0xaa : 0xbb) && ram[257] == ram[256]);
        if (!j)
            REQUIRE(stateSave());
        if (j == 1) {
            REQUIRE(strstr(slotPath, "HW-") && !stateLoad());
            REQUIRE(stateSave());
            char hwFile[256];
            copystr(hwFile, slotPath);
            size_t sz = 0;
            void *other = SDL_LoadFile(hwFile, &sz);
            REQUIRE(other && sz > sizeof(Snapshot));
            ((Snapshot *)other)->version = SDL_crc32(0, "other", 5);
            ((Snapshot *)other)->headerCRC = SDL_crc32(0, other, offsetof(Snapshot, headerCRC));
            selectSlot(1);
            REQUIRE(fixture(slotPath, other, sz) && !stateLoad());
            SDL_free(other);
            selectSlot(-1);
            uiAction(28);
            REQUIRE(!accuracy && strictLive);
            menu = 4;
            snapUI(3);
            REQUIRE(stateLoad());
            uiAction(29);
            REQUIRE(accuracy && strictLive);
            selectSlot(2);
            switchGame(disc);
            REQUIRE(playing && strictLive && module && slot == 3 && menu == 4 && focus == 39);
            REQUIRE(!strcmp(game, "Bus.bin") && strstr(notice, "BIOS"));
        }
        if (j == 2) {
            REQUIRE(fps > 49 && fps < 51);
            deadline = 0;
            meter.start = 0;
            for (int i = 0; i < 60; i++) {
                runFrame();
                pace(true);
            }
            REQUIRE(meter.speed > 0);
            hotkey(SDLK_F10, 0);
            REQUIRE(menu == 6);
            snapUI(2);
            hotkey(SDLK_F10, 0);
            REQUIRE(menu == 0);
        }
    }
    /* Check the address-error exception with an odd word access.
       Vector 3 -> $240. The handler writes CCCC to the test location. */
    rom[0x1f0] = 'U';
    rom[14] = 2;
    rom[15] = 0x40;
    rom[512 + 13] = 0xff;
    rom[512 + 15] = 1;
    memcpy(rom + 0x240, instructions + 16, 10);
    rom[0x242] = 0xcc;
    rom[0x243] = 0xcc;
    REQUIRE(fixture("Bus.bin", rom, sizeof rom));
    switchGame("Bus.bin");
    REQUIRE(playing && strictLive);
    for (int j = 0; j < 10; j++)
        runFrame();
    Uint8 *m = core.get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
    REQUIRE(m);
    fprintf(stderr, "Odd address exception marker %02X%02X\n", m[256], m[257]);
    REQUIRE(m[256] == 0xcc && m[257] == 0xcc);
    unload();
    remove("Bus.bin");
    remove("Display.cfg");
    fprintf(stderr, "Accuracy profile regression PASS\n");
    return 0;
}
#undef REQUIRE
