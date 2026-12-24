/* Single non-seekable AVI pipe. Video and PCM are written in emulation order.
   The worker owns the encoder and a bounded queue. No desktop capture API. */
#define CW 960
#define CH 720
#define VB (CW * CH * 3)
#define SLOTS 8
typedef struct {
    unsigned char rgb[VB];
    int16_t audio[32768];
    int n;
} Packet;
static struct {
    Packet *q;
    SDL_Thread *thread;
    SDL_sem *room, *ready;
    SDL_atomic_t done, failed;
    int head, tail, freq;
    double hz;
    long long frames;
    char name[150];
#ifdef _WIN32
    HANDLE pipe, process;
#else
    FILE *pipe;
#endif
} rec;
static bool recording;
static bool encoderStart(void) {
    char cmd[1024];
    snprintf(cmd, sizeof cmd,
             "ffmpeg -nostdin -hide_banner -loglevel error -n -f avi -i pipe:0 "
             "-map 0:v:0 -map 0:a:0 -vf setsar=1 -c:v libx264 -threads 4 -preset veryfast -crf 16 "
             "-pix_fmt yuv420p -c:a aac -b:a 192k -movflags +faststart %s",
             rec.name);
#ifdef _WIN32
    SECURITY_ATTRIBUTES sa = {sizeof(sa), NULL, TRUE};
    HANDLE input = NULL;
    if (!CreatePipe(&input, &rec.pipe, &sa, 1024 * 1024))
        return false;
    SetHandleInformation(rec.pipe, HANDLE_FLAG_INHERIT, 0);
    HANDLE errors = CreateFileW(L"Encoder.log", GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS,
                                FILE_ATTRIBUTE_NORMAL, NULL);
    if (errors == INVALID_HANDLE_VALUE) {
        CloseHandle(input);
        CloseHandle(rec.pipe);
        return false;
    }
    STARTUPINFOW si = {0};
    PROCESS_INFORMATION pi = {0};
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = input;
    si.hStdOutput = errors;
    si.hStdError = errors;
    wchar_t wide[1024], exe[PATHLEN + 40];
    MultiByteToWideChar(CP_UTF8, 0, cmd, -1, wide, 1024);
    GetCurrentDirectoryW(PATHLEN, exe);
    wcscat(exe, L"\\ffmpeg.exe");
    BOOL ok = CreateProcessW(exe, wide, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
    CloseHandle(input);
    CloseHandle(errors);
    if (!ok) {
        CloseHandle(rec.pipe);
        return false;
    }
    CloseHandle(pi.hThread);
    rec.process = pi.hProcess;
#else
    strcat(cmd, " 2> Encoder.log");
    rec.pipe = popen(cmd, "w");
    if (!rec.pipe)
        return false;
#endif
    return true;
}
static bool sendBytes(const void *p, size_t n) {
#ifdef _WIN32
    DWORD sent = 0;
    return WriteFile(rec.pipe, p, (DWORD)n, &sent, NULL) && sent == n;
#else
    return fwrite(p, 1, n, rec.pipe) == n;
#endif
}
static bool encoderClose(void) {
#ifdef _WIN32
    CloseHandle(rec.pipe);
    DWORD code = 1;
    if (WaitForSingleObject(rec.process, INFINITE) == WAIT_OBJECT_0)
        GetExitCodeProcess(rec.process, &code);
    CloseHandle(rec.process);
    return code == 0;
#else
    return pclose(rec.pipe) == 0;
#endif
}
static bool header(void) {
    uint32_t buf[100];
    int j = 0;
#define TAG(s)                                                                                               \
    do {                                                                                                     \
        memcpy(&buf[j++], s, 4);                                                                             \
    } while (0)
#define NUM(...)                                                                                             \
    do {                                                                                                     \
        uint32_t a[] = {__VA_ARGS__};                                                                        \
        memcpy(buf + j, a, sizeof a);                                                                        \
        j += COUNT(a);                                                                                       \
    } while (0)
    TAG("RIFF");
    NUM(0xffffffff);
    TAG("AVI ");
    TAG("LIST");
    NUM(292);
    TAG("hdrl");
    TAG("avih");
    NUM(56, (unsigned)round(1e6 / rec.hz), 0, 0, 0, 0, 0, 2, 0, CW, CH, 0, 0, 0, 0);
    TAG("LIST");
    NUM(116);
    TAG("strl");
    TAG("strh");
    NUM(56);
    TAG("vids");
    TAG("DIB ");
    NUM(0, 0, 0, 100000, (unsigned)round(rec.hz * 100000), 0, 0, 0, 0xffffffff, 0, 0, 0);
    TAG("strf");
    NUM(40, 40, CW, CH, 24 * 65536 + 1, 0, VB, 0, 0, 0, 0);
    TAG("LIST");
    NUM(92);
    TAG("strl");
    TAG("strh");
    NUM(56);
    TAG("auds");
    NUM(0, 0, 0, 0, 1, rec.freq, 0, 0, 0, 0xffffffff, 4, 0, 0);
    TAG("strf");
    NUM(16, 2 * 65536 + 1, rec.freq, rec.freq * 4, 16 * 65536 + 4);
    TAG("LIST");
    NUM(0xffffffff);
    TAG("movi");
#undef TAG
#undef NUM
    return j == 81 && sendBytes(buf, j * 4);
}
static int encode(void *unused) {
    bool ok = header();
    while (ok) {
        SDL_SemWait(rec.ready);
        if (SDL_AtomicGet(&rec.done) && rec.tail == rec.head)
            break;
        Packet *p = &rec.q[rec.tail % SLOTS];
        uint32_t v = VB, a = p->n * 4;
        ok = sendBytes("00db", 4) && sendBytes(&v, 4) && sendBytes(p->rgb, v) && sendBytes("01wb", 4) &&
             sendBytes(&a, 4) && sendBytes(p->audio, a);
        rec.tail++;
        SDL_SemPost(rec.room);
    }
    if (!ok) {
        SDL_AtomicSet(&rec.failed, 1);
        SDL_SemPost(rec.room);
    }
    if (!encoderClose())
        SDL_AtomicSet(&rec.failed, 1);
    return 0;
}
static void freeCapture(void) {
    if (rec.ready)
        SDL_DestroySemaphore(rec.ready);
    if (rec.room)
        SDL_DestroySemaphore(rec.room);
    free(rec.q);
    memset(&rec, 0, sizeof rec);
}
static void stopCapture(void) {
    if (!recording)
        return;
    recording = false;
    SDL_AtomicSet(&rec.done, 1);
    SDL_SemPost(rec.ready);
    SDL_WaitThread(rec.thread, NULL);
    if (!rec.frames)
        say("No frames recorded");
    else if (SDL_AtomicGet(&rec.failed) || !exists(rec.name))
        say("Recording failed. Check Encoder.log and free space.");
    else
        say("Saved %s", rec.name);
    logcb(RETRO_LOG_INFO, "Recorded %lld frames at %.7f fps\n", rec.frames, rec.hz);
    freeCapture();
}
static void startCapture(void) {
    if (!playing || recording || paused || menu) {
        say("Start a game and resume play to record");
        return;
    }
    time_t now = time(NULL);
    char date[48];
    strftime(date, sizeof date, "%Y%m%d-%H%M%S", localtime(&now));
    int n = 0;
    do {
        snprintf(rec.name, sizeof rec.name, "Captures/%s-%s-%02d.mp4", systemId ? "Saturn" : "Genesis", date,
                 n++);
    } while (exists(rec.name));
    rec.hz = fps;
    rec.freq = rate;
    rec.q = calloc(SLOTS, sizeof(Packet));
    rec.ready = SDL_CreateSemaphore(0);
    rec.room = SDL_CreateSemaphore(SLOTS);
    if (!rec.q || !rec.ready || !rec.room || !encoderStart()) {
        freeCapture();
        say("Cannot start recorder. Check ffmpeg.exe and folder permissions.");
        return;
    }
    rec.thread = SDL_CreateThread(encode, "MP4", NULL);
    if (!rec.thread) {
        encoderClose();
        freeCapture();
        say("Could not start recording thread");
        return;
    }
    recording = true;
    say("Recording game and stereo audio  /  F5 to save");
}
static void captureFrame(void) {
    if (!recording)
        return;
    SDL_SemWait(rec.room);
    if (SDL_AtomicGet(&rec.failed)) {
        stopCapture();
        return;
    }
    Packet *p = &rec.q[rec.head % SLOTS];
    glReadPixels(0, 0, CW, CH, GL_BGR, GL_UNSIGNED_BYTE, p->rgb);
    if (samples) {
        p->n = samples;
        memcpy(p->audio, pcm, samples * 4);
    } else {
        p->n = (int)(llround((rec.frames + 1) * rec.freq / rec.hz) - llround(rec.frames * rec.freq / rec.hz));
        memset(p->audio, 0, p->n * 4);
    }
    rec.frames++;
    rec.head++;
    SDL_SemPost(rec.ready);
}
