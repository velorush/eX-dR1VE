/* Run twice in a disposable test directory, second time with RELOAD=1. */
static int exercise(void) {
    testing = true;
    quit = true;
    if (!playing || sessionOnly)
        return 3;
    int load = getenv("RELOAD") != NULL;
    FILE *f = fopen("sequence.bin", load ? "rb" : "wb");
    if (!f)
        return 4;
    bool shooter = !SDL_strcasecmp(base(game), "MANTIDAE.cue");
    int start = load ? 10 : shooter ? 535 : 600;
    for (int j = 0; j < start; j++) {
        masks[0] = ((!shooter && (j == 294 || j == 295)) || j == 425 || j == 426) ? 8 : 0;
        runFrame();
    }
    for (int i = 1; i <= 10; i++) {
        slot = i;
        slotStatus();
        if (load ? !stateLoad() : !stateSave()) {
            fprintf(stderr, "%s\n", notice);
            return 5;
        }
        int good = 0;
        for (int j = 0; j <= 60; j++) {
            if (j) {
                masks[0] = shooter ? (1u | ((i % 3 == 0) ? 64u : 128u)) : (i & 1 ? 129 : 1);
                runFrame();
            }
            unsigned h = SDL_crc32(0, pixels, pitchBytes * frameH);
            if (!load)
                fwrite(&h, 4, 1, f);
            else {
                unsigned x;
                if (fread(&x, 4, 1, f) != 1 || (!j && x != h))
                    return 7;
                if (x != h)
                    fprintf(stderr, "mismatch j=%d\n", j);
                good += x == h;
            }
        }
        if (load)
            fprintf(stderr, "slot %d: %d / 61 matches\n", i, good);
    }
    fclose(f);
    if (load) {
        enterSlots();
        expires = 0;
        dw = 960;
        dh = 720;
        drawUI();
        for (int i = 1; i <= 10; i++)
            if (!tiles[i].filled)
                return 8;
        unsigned char *data = malloc(960 * 720 * 3);
        if (!data)
            return 9;
        glReadPixels(0, 0, 960, 720, GL_RGB, GL_UNSIGNED_BYTE, data);
        FILE *pic = fopen("Screen10.rgb", "wb");
        if (!pic)
            return 9;
        fwrite(data, 1, 960 * 720 * 3, pic);
        fclose(pic);
        free(data);
    }
    return 0;
}
