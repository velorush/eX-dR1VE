#include "pvm.h"
#define PROCS(X)                                                                                             \
    X(CREATESHADER, CreateShader)                                                                            \
    X(SHADERSOURCE, ShaderSource)                                                                            \
    X(COMPILESHADER, CompileShader) X(GETSHADERIV, GetShaderiv) X(GETSHADERINFOLOG, GetShaderInfoLog)        \
        X(CREATEPROGRAM, CreateProgram) X(ATTACHSHADER, AttachShader) X(LINKPROGRAM, LinkProgram)            \
            X(GETPROGRAMIV, GetProgramiv) X(DELETESHADER, DeleteShader) X(USEPROGRAM, UseProgram)            \
                X(GETUNIFORMLOCATION, GetUniformLocation) X(UNIFORM1I, Uniform1i) X(UNIFORM1F, Uniform1f)    \
                    X(UNIFORM2F, Uniform2f) X(ACTIVETEXTURE, ActiveTexture)                                  \
                        X(GENFRAMEBUFFERS, GenFramebuffers) X(BINDFRAMEBUFFER, BindFramebuffer)              \
                            X(FRAMEBUFFERTEXTURE2D, FramebufferTexture2D)                                    \
                                X(CHECKFRAMEBUFFERSTATUS, CheckFramebufferStatus)
#define DEF(tag, n) static PFNGL##tag##PROC g##n;
PROCS(DEF)
static GLuint maskProg, pvmProg, world, lightMap, sceneTex, fbo;
static int tw, th, sw, sh, dw, dh;
static GLuint program(const char *fragment) {
    const char *vert =
        "#version 120\nvarying vec2 uv;void main(){uv=gl_MultiTexCoord0.xy;gl_Position=gl_Vertex;}";
    GLuint p = gCreateProgram();
    GLint ok = 0;
    for (int i = 0; i < 2; i++) {
        GLuint s = gCreateShader(i ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER);
        const char *text = i ? fragment : vert;
        gShaderSource(s, 1, &text, NULL);
        gCompileShader(s);
        gGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char msg[4096];
            gGetShaderInfoLog(s, sizeof msg, NULL, msg);
            logcb(RETRO_LOG_ERROR, "%s\n", msg);
            return 0;
        }
        gAttachShader(p, s);
        gDeleteShader(s);
    }
    gLinkProgram(p);
    gGetProgramiv(p, GL_LINK_STATUS, &ok);
    return ok ? p : 0;
}
static GLuint texture(int filter) {
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return tex;
}
static bool initGL(void) {
#define LOAD(tag, n)                                                                                         \
    g##n = SDL_GL_GetProcAddress("gl" #n);                                                                   \
    if (!g##n)                                                                                               \
        return false;
    PROCS(LOAD)
    maskProg = program(maskSource);
    pvmProg = program(pvmSource);
    if (!maskProg || !pvmProg)
        return false;
    world = texture(GL_NEAREST);
    lightMap = texture(GL_LINEAR);
    sceneTex = texture(GL_LINEAR);
    gGenFramebuffers(1, &fbo);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glDisable(GL_DITHER);
    return true;
}
static void target(GLuint tex, int w, int h) {
    gBindFramebuffer(GL_FRAMEBUFFER, fbo);
    gFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
    glViewport(0, 0, w, h);
}
static void quad(int invert) {
    glBegin(GL_QUADS);
    glTexCoord2f(0, invert);
    glVertex2f(-1, -1);
    glTexCoord2f(1, invert);
    glVertex2f(1, -1);
    glTexCoord2f(1, 1 - invert);
    glVertex2f(1, 1);
    glTexCoord2f(0, 1 - invert);
    glVertex2f(-1, 1);
    glEnd();
}
/* The game and UI share the selected CRT style, each with its own bloom texture.
   Menus render straight to the display and never touch the capture target. */
static void pvmLight(GLuint light, int tw, int th) {
    if (crt && glow) {
        target(light, (tw + 1) / 2, (th + 1) / 2);
        gUseProgram(maskProg);
        gUniform2f(gGetUniformLocation(maskProg, "pixel"), 1.f / tw, 1.f / th);
        gUniform1f(gGetUniformLocation(maskProg, "night"), 0);
        quad(0);
    }
}
static void pvmDraw(GLuint light, int rw, int rh, bool ui) {
    gActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, light);
    gActiveTexture(GL_TEXTURE0);
    gUseProgram(pvmProg);
#define SCALAR(n, v) gUniform1f(gGetUniformLocation(pvmProg, n), v)
    gUniform1i(gGetUniformLocation(pvmProg, "lightMap"), 1);
    gUniform2f(gGetUniformLocation(pvmProg, "outputPixel"), 1.f / rw, 1.f / rh);
    SCALAR("beam", rh >= 1400 ? 5 : rh >= 960 ? 4 : 3);
    SCALAR("lines", lines * .01f);
    /* Reduce color fringing on the small UI glyphs only. */
    SCALAR("split", split * (ui ? .0032f : .01f));
    SCALAR("glow", glow * .01f);
    SCALAR("power", crt ? 1 : 0);
    gUniform1i(gGetUniformLocation(pvmProg, "style"), crtStyle);
    gUniform2f(gGetUniformLocation(pvmProg, "pixel"), 1.f / (ui ? 320 : tw), 1.f / (ui ? 240 : th));
    SCALAR("strength", ui ? .68f : 1.f);
    quad(1);
    gUseProgram(0);
#undef SCALAR
}
static void render(bool take) {
    SDL_GL_GetDrawableSize(window, &dw, &dh);
    int w = SDL_max(1, SDL_min(dw, dh * 4 / 3)), h = SDL_max(1, SDL_min(dh, dw * 3 / 4));
    int rw = recording ? CW : w, rh = recording ? CH : h;
    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
    glColor3f(1, 1, 1);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glClearColor(.008, .010, .015, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    if (!frameW || !frameH) {
        if (take && recording) {
            glBindTexture(GL_TEXTURE_2D, sceneTex);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, CW, CH, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
            sw = CW;
            sh = CH;
            target(sceneTex, CW, CH);
            glClear(GL_COLOR_BUFFER_BIT);
            captureFrame();
            gBindFramebuffer(GL_FRAMEBUFFER, 0);
        }
        return;
    }
    int lw = (frameW + 1) / 2, lh = (frameH + 1) / 2;
    if (sw != rw || sh != rh) {
        sw = rw;
        sh = rh;
        glBindTexture(GL_TEXTURE_2D, sceneTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, rw, rh, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    }
    if (tw != frameW || th != frameH) {
        tw = frameW;
        th = frameH;
        glBindTexture(GL_TEXTURE_2D, lightMap);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, lw, lh, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
        glBindTexture(GL_TEXTURE_2D, world);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, tw, th, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
        dirty = true;
    }
    glBindTexture(GL_TEXTURE_2D, world);
    if (dirty) {
        int type = pixelFormat == 2 ? GL_UNSIGNED_SHORT_5_6_5
                                    : (pixelFormat == 1 ? GL_UNSIGNED_BYTE : GL_UNSIGNED_SHORT_1_5_5_5_REV);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, tw, th, pixelFormat == 2 ? GL_RGB : GL_BGRA, type, pixels);
        dirty = false;
    }
    pvmLight(lightMap, tw, th);
    target(sceneTex, rw, rh);
    pvmDraw(lightMap, rw, rh, false);
    if (take && recording)
        captureFrame();
    gBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport((dw - w) / 2, (dh - h) / 2, w, h);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, sceneTex);
    quad(0);
    glDisable(GL_TEXTURE_2D);
}
