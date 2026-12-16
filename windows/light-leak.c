/*
 * Light Leak screensaver - Windows build (.scr)
 * C + Win32 + OpenGL (WGL). No DLLs to ship; cross-compiles with mingw-w64.
 *
 *   /s            run as the screensaver (all monitors)
 *   /p <hwnd>     draw the small preview inside Screen Saver Settings
 *   /c            settings (there are none - shows a note)
 *   /w            run in a normal window for testing (Esc to close)
 *
 * Build:  sh windows/build.sh      (needs mingw-w64; works from macOS, Linux or MSYS2)
 */
#include <windows.h>
#include <GL/gl.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../shaders/shaders.h"

/* ======================= settings (same as the HTML version) ======================= */
#define SHOT_MIN      1.9
#define SHOT_MAX      2.8
#define FILM_FPS      24
#define STROBE_CHANCE 0.3
#define LETTERBOX     1        /* 2.39:1 frame; 0 = fill the screen */
#define RENDER_SCALE  0.6f
static const char *TITLE_TEXT = "ECLECTIC DESIGNS";
#define TITLE_SCENE   7        /* the frosted blue field */
#define TITLE_WIDTH   0.62f
#define TITLE_SLANT   0.25f
#define TITLE_INVERT  0
static const float TITLE_COLOR[3] = {0.84f, 0.93f, 1.0f};
static const float TITLE_HALO[3]  = {0.22f, 0.42f, 1.0f};
#define TITLE_WIGGLE  1.0f
#define NUM_SCENES    13
/* =================================================================================== */
#define MAX_VIEWS 16

/* ---- OpenGL entry points newer than the 1.1 that opengl32.dll exports ---- */
typedef char GLchar;
typedef ptrdiff_t GLsizeiptr;
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#define GL_ARRAY_BUFFER 0x8892
#define GL_STATIC_DRAW 0x88E4
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_VERTEX_SHADER 0x8B31
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_FRAMEBUFFER 0x8D40
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_TEXTURE0 0x84C0
#define GL_BGR_FMT 0x80E0

#define GLFUNCS \
  X(GLuint, glCreateShader, (GLenum), 0) \
  X(void, glShaderSource, (GLuint, GLsizei, const GLchar **, const GLint *), 0) \
  X(void, glCompileShader, (GLuint), 0) \
  X(void, glGetShaderiv, (GLuint, GLenum, GLint *), 0) \
  X(void, glGetShaderInfoLog, (GLuint, GLsizei, GLsizei *, GLchar *), 0) \
  X(GLuint, glCreateProgram, (void), 0) \
  X(void, glAttachShader, (GLuint, GLuint), 0) \
  X(void, glBindAttribLocation, (GLuint, GLuint, const GLchar *), 0) \
  X(void, glLinkProgram, (GLuint), 0) \
  X(void, glGetProgramiv, (GLuint, GLenum, GLint *), 0) \
  X(void, glGetProgramInfoLog, (GLuint, GLsizei, GLsizei *, GLchar *), 0) \
  X(void, glUseProgram, (GLuint), 0) \
  X(GLint, glGetUniformLocation, (GLuint, const GLchar *), 0) \
  X(void, glUniform1f, (GLint, GLfloat), 0) \
  X(void, glUniform2f, (GLint, GLfloat, GLfloat), 0) \
  X(void, glUniform3fv, (GLint, GLsizei, const GLfloat *), 0) \
  X(void, glUniform4f, (GLint, GLfloat, GLfloat, GLfloat, GLfloat), 0) \
  X(void, glUniform4fv, (GLint, GLsizei, const GLfloat *), 0) \
  X(void, glUniform1i, (GLint, GLint), 0) \
  X(void, glGenBuffers, (GLsizei, GLuint *), 0) \
  X(void, glBindBuffer, (GLenum, GLuint), 0) \
  X(void, glBufferData, (GLenum, GLsizeiptr, const void *, GLenum), 0) \
  X(void, glEnableVertexAttribArray, (GLuint), 0) \
  X(void, glVertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void *), 0) \
  X(void, glGenFramebuffers, (GLsizei, GLuint *), "glGenFramebuffersEXT") \
  X(void, glDeleteFramebuffers, (GLsizei, const GLuint *), "glDeleteFramebuffersEXT") \
  X(void, glBindFramebuffer, (GLenum, GLuint), "glBindFramebufferEXT") \
  X(void, glFramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint), "glFramebufferTexture2DEXT") \
  X(void, glActiveTexture, (GLenum), "glActiveTextureARB")
#define X(ret, name, args, alt) static ret (APIENTRY *p_##name) args;
GLFUNCS
#undef X

static int g_mode = 'c';          /* s, p, w or c */
static const char *g_selftest;    /* build check: file to save one frame to (see BUILDING notes in README) */

static void fail(const char *msg) {
  if (g_selftest) { FILE *f = fopen(g_selftest, "wb"); if (f) { fprintf(f, "FAILED: %s", msg); fclose(f); } }
  else if (g_mode != 'p') MessageBoxA(NULL, msg, "Light Leak", MB_OK | MB_ICONERROR);
  ExitProcess(1);
}
static void *gl_proc(const char *name) {
  void *p = (void *)wglGetProcAddress(name);
  if (p == (void *)1 || p == (void *)2 || p == (void *)3 || p == (void *)-1) p = NULL;
  return p;
}
static void load_gl(void) {
  static char msg[160];
#define X(ret, name, args, alt) \
  p_##name = (ret (APIENTRY *) args)gl_proc(#name); \
  if (!p_##name && alt) p_##name = (ret (APIENTRY *) args)gl_proc(alt ? alt : ""); \
  if (!p_##name) { snprintf(msg, sizeof msg, "OpenGL function %s is missing. Please update your graphics driver.", #name); fail(msg); }
  GLFUNCS
#undef X
}


/* ---- helpers ---- */
static double R(void) { return rand() / (RAND_MAX + 1.0); }
static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

static GLuint compile(GLenum type, const char *src) {
  GLuint s = p_glCreateShader(type); GLint ok = 0; static char log[4096 + 32];
  p_glShaderSource(s, 1, &src, NULL); p_glCompileShader(s); p_glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) { strcpy(log, "Shader error:\n"); p_glGetShaderInfoLog(s, 4096, NULL, log + strlen(log)); fail(log); }
  return s;
}
static GLuint program(const char *fs) {
  GLuint p = p_glCreateProgram(); GLint ok = 0; static char log[4096 + 32];
  p_glAttachShader(p, compile(GL_VERTEX_SHADER, VERT_SRC)); p_glAttachShader(p, compile(GL_FRAGMENT_SHADER, fs));
  p_glBindAttribLocation(p, 0, "a"); p_glLinkProgram(p); p_glGetProgramiv(p, GL_LINK_STATUS, &ok);
  if (!ok) { strcpy(log, "Shader link error:\n"); p_glGetProgramInfoLog(p, 4096, NULL, log + strlen(log)); fail(log); }
  return p;
}
#define U(prog, name) p_glGetUniformLocation(prog, name)

static void tex_params(void) {
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}
/* upload a top-down RGBA buffer (flipped so row 0 ends up at the top of the frame) */
static void upload_rgba(GLuint tex, int w, int h, const unsigned char *top_down) {
  unsigned char *flip = malloc((size_t)w * h * 4);
  for (int y = 0; y < h; y++) memcpy(flip + (size_t)(h - 1 - y) * w * 4, top_down + (size_t)y * w * 4, (size_t)w * 4);
  glBindTexture(GL_TEXTURE_2D, tex); glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, flip); tex_params();
  free(flip);
}

/* ======================= title lettering (code-drawn, slanted, scanlined) ======================= */
/* unit grid: cap height 1, y up. rect = x0,y0,x1,y1, radius TL,TR,BR,BL. glyph = outer box minus counters */
typedef struct { char c; float w; float o[8]; int ns; float s[4][8]; } Glyph;
#define ST .34f
#define BR .26f
static const Glyph GLYPHS[] = {
  {'A',1,  {0,0,1,1,.4f,0,0,0}, 2, {{ST,-.1f,1-ST,.3f},{ST,.48f,1-ST,1-BR,.12f,0,0,0}}},
  {'B',1,  {0,0,1,1,0,.3f,.3f,0}, 3, {{ST,.6f,1-ST,1-BR,0,.08f,0,0},{ST,BR,1-ST,.42f,0,.06f,.06f,0},{.78f,.44f,1.1f,.58f}}},
  {'C',.92f,{0,0,.92f,1,.32f,0,0,.32f}, 1, {{ST,BR,1.05f,1-BR,.06f,0,0,.06f}}},
  {'D',1,  {0,0,1,1,0,.4f,.3f,0}, 1, {{ST,BR,1-ST,1-BR,0,.12f,.08f,0}}},
  {'E',.9f,{0,0,.9f,1}, 3, {{ST,.61f,1,1-BR},{ST,BR,1,.39f},{.68f,.38f,1,.62f}}},
  {'F',.88f,{0,0,.88f,1}, 3, {{ST,.61f,1,1-BR},{ST,-.1f,1,.39f},{.66f,.38f,1,.62f}}},
  {'G',1,  {0,0,1,1,.32f,0,.28f,.32f}, 3, {{ST,.57f,1.1f,1-BR,.06f,0,0,0},{ST,BR,1-ST,.37f,0,0,0,.06f},{ST,.36f,.5f,.58f}}},
  {'H',1,  {0,0,1,1}, 2, {{ST,.62f,1-ST,1.1f},{ST,-.1f,1-ST,.38f}}},
  {'I',.3f,{0,0,.3f,1}, 0, {{0}}},
  {'L',.84f,{0,0,.84f,1}, 1, {{ST,BR,1,1.1f}}},
  {'M',1.3f,{0,0,1.3f,1,0,.35f,0,0}, 2, {{ST,-.1f,.5f,1-BR,0,.1f,0,0},{.8f,-.1f,1.3f-ST,1-BR,0,.1f,0,0}}},
  {'N',1,  {0,0,1,1,0,.4f,0,0}, 1, {{ST,-.1f,1-ST,1-BR,0,.12f,0,0}}},
  {'O',1,  {0,0,1,1,.32f,.32f,.32f,.32f}, 1, {{ST,BR,1-ST,1-BR,.08f,.08f,.08f,.08f}}},
  {'P',.96f,{0,0,.96f,1,0,.34f,.2f,0}, 2, {{ST,.56f,.96f-ST,1-BR,0,.08f,.05f,0},{ST,-.1f,1.1f,.36f}}},
  {'R',.96f,{0,0,.96f,1,0,.4f,0,0}, 2, {{ST,-.1f,1.1f,1-BR},{.6f,-.1f,1.1f,.62f}}},
  {'S',.94f,{0,0,.94f,1,.3f,0,.3f,0}, 2, {{ST,.61f,1.05f,1-BR,.05f,0,0,0},{-.1f,BR,.94f-ST,.39f,0,0,.05f,0}}},
  {'T',.96f,{0,0,.96f,1}, 2, {{-.1f,-.1f,.33f,1-BR},{.63f,-.1f,1.1f,1-BR}}},
  {'U',1,  {0,0,1,1,0,0,.4f,.4f}, 1, {{ST,BR,1-ST,1.1f,0,0,.12f,.12f}}},
  {'V',1,  {0,0,1,1,0,0,.5f,0}, 1, {{ST,.3f,1-ST,1.1f,0,0,.2f,0}}},
  {'W',1.3f,{0,0,1.3f,1,0,0,.35f,.35f}, 2, {{ST,BR,.5f,1.1f,0,0,.1f,0},{.8f,BR,1.3f-ST,1.1f,0,0,.1f,0}}},
  {'X',1,  {0,0,1,1}, 4, {{ST,.62f,1-ST,1.1f},{ST,-.1f,1-ST,.38f},{-.1f,.38f,.12f,.62f},{.88f,.38f,1.1f,.62f}}},
  {'Y',1,  {0,0,1,1,0,0,.3f,0}, 2, {{ST,.5f,1-ST,1.1f,0,0,.12f,0},{-.1f,-.1f,.7f,.32f}}},
  {'Z',.94f,{0,0,.94f,1}, 2, {{-.1f,.61f,.94f-ST,1-BR},{ST,BR,1.05f,.39f}}},
};
static const Glyph *find_glyph(char c) {
  for (size_t i = 0; i < sizeof GLYPHS / sizeof *GLYPHS; i++) if (GLYPHS[i].c == c) return &GLYPHS[i];
  return NULL;
}
static float sd_rrect(float px, float py, const float *r) {
  float cx = (r[0] + r[2]) * .5f, cy = (r[1] + r[3]) * .5f, hx = (r[2] - r[0]) * .5f, hy = (r[3] - r[1]) * .5f;
  float rad = px > cx ? (py > cy ? r[5] : r[6]) : (py > cy ? r[4] : r[7]);
  float m = fminf(hx, hy); if (rad > m) rad = m;
  float qx = fabsf(px - cx) - hx + rad, qy = fabsf(py - cy) - hy + rad;
  float ox = fmaxf(qx, 0), oy = fmaxf(qy, 0);
  return sqrtf(ox * ox + oy * oy) + fminf(fmaxf(qx, qy), 0) - rad;
}
typedef struct { const Glyph *g; float x; } Placed;
static Placed placed[128]; static int nplaced; static float t_sc, t_ox, t_by, t_total;
static float title_cov(float xf, float yf) {   /* pixel coords (top-down) -> letter coverage 0..1 */
  float gy = (t_by - yf) / t_sc, gx = (xf - t_ox) / t_sc - TITLE_SLANT * gy;
  float d = 1e9f;
  for (int i = 0; i < nplaced; i++) {
    const Glyph *g = placed[i].g; float lx = gx - placed[i].x;
    if (lx < -.3f || lx > g->w + .3f) continue;
    float dg = sd_rrect(lx, gy, g->o);
    for (int k = 0; k < g->ns; k++) dg = fmaxf(dg, -sd_rrect(lx, gy, g->s[k]));
    d = fminf(d, dg);
  }
  float cut[8] = {-2, 1 - BR - .055f, t_total + 2, 1 - BR, 0, 0, 0, 0};   /* the split under each top band */
  d = fmaxf(d, -sd_rrect(gx, gy, cut));
  return clampf(.5f - d * t_sc, 0, 1);
}
static unsigned char *build_title(int bw, int bh, int *ow, int *oh) {
  int w = bw < 2560 ? bw : 2560, h = (int)lroundf((float)bh * w / bw); if (h < 2) h = 2;
  const float GAP = .13f, SPACE = .5f, K = TITLE_SLANT;
  nplaced = 0; float x = 0; size_t n = strlen(TITLE_TEXT);
  for (size_t i = 0; i < n && nplaced < 128; i++) {
    const Glyph *g = find_glyph(TITLE_TEXT[i] >= 'a' && TITLE_TEXT[i] <= 'z' ? TITLE_TEXT[i] - 32 : TITLE_TEXT[i]);
    if (g) { placed[nplaced].g = g; placed[nplaced].x = x; nplaced++; x += g->w; } else x += SPACE;
    if (i + 1 < n) x += GAP;
  }
  t_total = x + K;
  t_sc = fminf(TITLE_WIDTH * w / t_total, h * .2f);
  t_ox = (w - t_total * t_sc) / 2; t_by = roundf(h / 2.f + t_sc / 2);
  unsigned char *buf = calloc((size_t)w * h * 4, 1);
  float P = t_sc / 12.5f, y0 = t_by - t_sc - P;
  int nb = (int)ceilf((t_by + P - y0) / P) + 1;
  float *jx = malloc(sizeof(float) * nb);
  long seed = 7; for (int b = 0; b < nb; b++) { seed = (seed * 16807) % 2147483647; jx[b] = ((float)seed / 2147483647.f - .5f) * t_sc * .035f; }
  for (int py = 0; py < h; py++) {
    float yc = py + .5f; int b = (int)floorf((yc - y0) / P);
    if (b < 0 || y0 + b * P >= t_by + P || b >= nb) continue;
    /* scanline darkening: rows [round(yk+.62P), +max(1,.24P)) */
    float dark = 0;
    for (int k = b - 1; k <= b + 1; k++) {
      float ys = roundf(y0 + k * P + P * .62f), ye = ys + fmaxf(1, P * .24f);
      float ov = fminf((float)py + 1, ye) - fmaxf((float)py, ys); if (ov > 0) dark += ov;
    }
    dark = clampf(dark, 0, 1);
    for (int px = 0; px < w; px++) {
      float c = title_cov(px + .5f - jx[b], yc) * (1 - dark);
      unsigned char v = (unsigned char)lroundf(c * 255);
      unsigned char *p = buf + ((size_t)py * w + px) * 4; p[0] = p[1] = p[2] = v; p[3] = 255;
    }
  }
  free(jx); *ow = w; *oh = h; return buf;
}

/* ======================= film-edge numbers (tiny stroke font for digits) ======================= */
/* grid 0..4 wide, 0..7 tall (0 = top); polylines separated by NAN, digit ends with NAN,NAN */
static const float DIGITS[10][40] = {
  {0,1, 1,0, 3,0, 4,1, 4,6, 3,7, 1,7, 0,6, 0,1, NAN, NAN},
  {1,1.2f, 2.5f,0, 2.5f,7, NAN, NAN},
  {0,1, 1,0, 3,0, 4,1, 4,2.5f, 0,7, 4,7, NAN, NAN},
  {0,1, 1,0, 3,0, 4,1, 4,2.5f, 3,3.5f, 1.5f,3.5f, NAN, 3,3.5f, 4,4.5f, 4,6, 3,7, 1,7, 0,6, NAN, NAN},
  {3,7, 3,0, 0,5, 4,5, NAN, NAN},
  {4,0, .5f,0, 0,3.3f, 3,3, 4,4, 4,6, 3,7, 1,7, 0,6, NAN, NAN},
  {3.5f,0, 1,0, 0,1.5f, 0,6, 1,7, 3,7, 4,6, 4,4.2f, 3,3.3f, 1,3.3f, 0,4.2f, NAN, NAN},
  {0,0, 4,0, 1.5f,7, NAN, NAN},
  {1,3.5f, 0,2.5f, 0,1, 1,0, 3,0, 4,1, 4,2.5f, 3,3.5f, 1,3.5f, 0,4.5f, 0,6, 1,7, 3,7, 4,6, 4,4.5f, 3,3.5f, NAN, NAN},
  {4,2.8f, 3,3.7f, 1,3.7f, 0,2.8f, 0,1, 1,0, 3,0, 4,1, 4,6, 3,7, .5f,7, NAN, NAN},
};
static float seg_dist(float px, float py, float ax, float ay, float bx, float by) {
  float vx = bx - ax, vy = by - ay, wx = px - ax, wy = py - ay;
  float t = clampf((wx * vx + wy * vy) / (vx * vx + vy * vy + 1e-9f), 0, 1);
  float dx = wx - t * vx, dy = wy - t * vy; return sqrtf(dx * dx + dy * dy);
}
/* draw a digit string; mode 0 = add colour (premultiplied), mode 1 = paint over */
static void draw_digits(float *rgb, int W, int H, const char *s, float x, float base, float fs,
                        const float col[3], float alpha, int mode) {
  float u = fs * .1f, sw = fs * .095f, adv = fs * .56f;
  for (const char *c = s; *c; c++) {
    if (*c < '0' || *c > '9') { x += fs * .28f; continue; }
    const float *d = DIGITS[*c - '0'];
    float gx = x + fs * .06f, top = base - 7 * u;
    int x0 = (int)floorf(gx - sw), x1 = (int)ceilf(gx + 4 * u + sw), y0 = (int)floorf(top - sw), y1 = (int)ceilf(base + sw);
    for (int py = y0; py <= y1; py++) {
      if (py < 0 || py >= H) continue;
      for (int px = x0; px <= x1; px++) {
        if (px < 0 || px >= W) continue;
        float best = 1e9f;
        for (int i = 0; i + 1 < 40; ) {
          if (isnan(d[i])) { if (isnan(d[i + 1])) break; i++; continue; }
          if (i + 3 < 40 && !isnan(d[i + 2]))
            best = fminf(best, seg_dist(px + .5f, py + .5f, gx + d[i] * u, top + d[i + 1] * u, gx + d[i + 2] * u, top + d[i + 3] * u));
          i += 2;
        }
        float cov = clampf(sw / 2 - best + .5f, 0, 1) * alpha;
        float *p = rgb + ((size_t)py * W + px) * 3;
        for (int k = 0; k < 3; k++) p[k] = mode == 0 ? fminf(1, p[k] + col[k] * cov) : p[k] + (col[k] - p[k]) * cov;
      }
    }
    x += adv;
  }
}

/* ======================= shots ======================= */
typedef struct {
  int id, strobe, cutFx, codes; double start, dur, toff; float seed[4], drift, expo, codeX;
  char top[96], bot[96], strip[96];
} Shot;
static Shot shot; static int recent[4] = {-1, -1, -1, -1}, have_shot = 0, forced_scene = -1;
static void new_shot(double T) {
  int id;
  if (forced_scene >= 0) id = forced_scene;
  else {
    int ok; do { id = (int)(R() * NUM_SCENES); ok = 1; for (int i = 0; i < 4; i++) if (recent[i] == id) ok = 0; } while (!ok);
    for (int i = 0; i < 3; i++) { recent[i] = recent[i + 1]; }
    recent[3] = id;
  }
  double fx = R();
  shot.id = id; shot.start = T; shot.dur = SHOT_MIN + R() * (SHOT_MAX - SHOT_MIN);
  for (int i = 0; i < 4; i++) shot.seed[i] = (float)R();
  shot.toff = R() * 50; shot.strobe = R() < STROBE_CHANCE;
  shot.cutFx = fx < .2 ? 1 : (fx < .5 ? 2 : 0);
  shot.drift = (float)((R() - .5) * .03); shot.expo = (float)(.85 + R() * .3);
  shot.codes = R() < .45 ? (R() < .7 ? 1 : 2) : 0;
  int a = 40 + (int)(R() * 10), b = 100 + (int)(R() * 900), c = 100 + (int)(R() * 900);
  snprintf(shot.top, sizeof shot.top, "%d %d         %d", a, b, c / 10);
  snprintf(shot.bot, sizeof shot.bot, "%d          %d      %d  %d", 100 + (int)(R() * 900), 40 + (int)(R() * 10), 40 + (int)(R() * 10), 40 + (int)(R() * 10));
  snprintf(shot.strip, sizeof shot.strip, "0%d7%d  0%d%d 0%d%d", 40 + (int)(R() * 10), 40 + (int)(R() * 10),
           100 + (int)(R() * 900), 40 + (int)(R() * 10), 100 + (int)(R() * 900), 100 + (int)(R() * 900));
  shot.codeX = (float)(.15 + R() * .3);
  have_shot = 1;
}
static unsigned char *build_codes(int W, int H) {
  float *rgb = calloc((size_t)W * H * 3, sizeof(float));
  float fs = H * .065f;
  if (shot.codes == 1) {
    const float amber[3] = {1, .66f, .16f};
    draw_digits(rgb, W, H, shot.top, W * shot.codeX, fs * .45f, fs, amber, .82f, 0);
    draw_digits(rgb, W, H, shot.bot, W * (shot.codeX + .08f), H + fs * .4f, fs, amber, .82f, 0);
  } else if (shot.codes == 2) {
    float band = fs * .9f; int ys = (int)floorf(H - band * .55f);
    for (int y = ys < 0 ? 0 : ys; y < H; y++) for (int x = 0; x < W; x++) {
      float *p = rgb + ((size_t)y * W + x) * 3; p[0] = .92f * .85f; p[1] = .35f * .85f; p[2] = .08f * .85f;
    }
    const float dark[3] = {.47f, .08f, .02f};
    draw_digits(rgb, W, H, shot.strip, W * .27f, H + fs * .45f, fs * 1.05f, dark, .9f, 1);
  }
  unsigned char *out = malloc((size_t)W * H * 4);
  for (size_t i = 0; i < (size_t)W * H; i++) {
    out[i * 4] = (unsigned char)lroundf(clampf(rgb[i * 3], 0, 1) * 255); out[i * 4 + 1] = (unsigned char)lroundf(clampf(rgb[i * 3 + 1], 0, 1) * 255);
    out[i * 4 + 2] = (unsigned char)lroundf(clampf(rgb[i * 3 + 2], 0, 1) * 255); out[i * 4 + 3] = 255;
  }
  free(rgb); return out;
}

/* ======================= renderer ======================= */
typedef struct { int x, y, w, h; } View;      /* one per monitor, in window GL coordinates (bottom-left origin) */
static GLuint sceneProg, postProg, sceneTex, fbo, titleTex, codesTex;
static View views[MAX_VIEWS]; static int nviews, sw, sh, codesW, codesH;
static LARGE_INTEGER qpf, t0q; static long lastF = -1;

static double now_s(void) { LARGE_INTEGER n; QueryPerformanceCounter(&n); return (double)(n.QuadPart - t0q.QuadPart) / (double)qpf.QuadPart; }
static void letterboxed(int w, int h, int *bw, int *bh) {
  *bw = w; *bh = h;
  if (LETTERBOX) { const double ar = 2.39; if ((double)w / h > ar) *bw = (int)floor(h * ar + .5); else *bh = (int)floor(w / ar + .5); }
  if (*bw < 2) *bw = 2;
  if (*bh < 2) *bh = 2;
}
/* the scene, title and film-edge numbers are made once, at the size of the largest monitor's picture */
static void setup_views(const View *vs, int n) {
  int i, maxW = 2, maxH = 2, tw, th; unsigned char *t;
  nviews = n > MAX_VIEWS ? MAX_VIEWS : n; memcpy(views, vs, (size_t)nviews * sizeof(View));
  for (i = 0; i < nviews; i++) { int bw, bh; letterboxed(views[i].w, views[i].h, &bw, &bh); if ((double)bw * bh > (double)maxW * maxH) { maxW = bw; maxH = bh; } }
  sw = (int)(maxW * RENDER_SCALE); sh = (int)(maxH * RENDER_SCALE);
  if (sw < 2) sw = 2;
  if (sh < 2) sh = 2;
  if (sceneTex) glDeleteTextures(1, &sceneTex);
  if (fbo) p_glDeleteFramebuffers(1, &fbo);
  glGenTextures(1, &sceneTex); glBindTexture(GL_TEXTURE_2D, sceneTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, sw, sh, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL); tex_params();
  p_glGenFramebuffers(1, &fbo); p_glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, sceneTex, 0);
  p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
  t = build_title(maxW, maxH, &tw, &th); upload_rgba(titleTex, tw, th, t); free(t);
  codesW = maxW / 2 > 2 ? maxW / 2 : 2; codesH = maxH / 2 > 2 ? maxH / 2 : 2;
  if (have_shot) { unsigned char *c = build_codes(codesW, codesH); upload_rgba(codesTex, codesW, codesH, c); free(c); }
}
static void init_gl(const View *vs, int n) {
  static const float tri[] = {-1, -1, 3, -1, -1, 3};
  typedef BOOL (WINAPI *swapfn)(int);
  swapfn swap; GLuint vb;
  load_gl();
  swap = (swapfn)gl_proc("wglSwapIntervalEXT"); if (swap) swap(1);
  sceneProg = program(SCENE_SRC); postProg = program(POST_SRC);
  p_glGenBuffers(1, &vb); p_glBindBuffer(GL_ARRAY_BUFFER, vb);
  p_glBufferData(GL_ARRAY_BUFFER, sizeof tri, tri, GL_STATIC_DRAW);
  p_glEnableVertexAttribArray(0); p_glVertexAttribPointer(0, 2, GL_FLOAT, 0, 0, 0);
  glGenTextures(1, &titleTex); glGenTextures(1, &codesTex);
  setup_views(vs, n);
  QueryPerformanceFrequency(&qpf); QueryPerformanceCounter(&t0q);
}
/* draws one film frame (24 per second); returns 0 when the current one is still showing */
static int render(int winW, int winH) {
  double T = now_s(), Tq, age; long F = (long)floor(T * FILM_FPS); int k, i, flash; float fr;
  if (F == lastF) return 0;
  lastF = F; Tq = (double)F / FILM_FPS;
  if (!have_shot || Tq - shot.start >= shot.dur) {
    unsigned char *c;
    new_shot(Tq);
    c = build_codes(codesW, codesH); upload_rgba(codesTex, codesW, codesH, c); free(c);
  }
  age = Tq - shot.start; k = (int)floor(age * FILM_FPS + .5);
  fr = (float)(F % 997);

  p_glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, sw, sh);
  p_glUseProgram(sceneProg);
  p_glUniform2f(U(sceneProg, "uRes"), (float)sw, (float)sh);
  p_glUniform1f(U(sceneProg, "uT"), (float)(age + shot.toff)); p_glUniform1f(U(sceneProg, "uAge"), (float)age);
  p_glUniform1f(U(sceneProg, "uFrame"), fr); p_glUniform1f(U(sceneProg, "uId"), (float)shot.id);
  p_glUniform1f(U(sceneProg, "uVar"), shot.strobe ? (float)(F % 2) : 0.f);
  p_glUniform1f(U(sceneProg, "uDrift"), shot.drift); p_glUniform4fv(U(sceneProg, "uSeed"), 1, shot.seed);
  glDrawArrays(GL_TRIANGLES, 0, 3);

  p_glBindFramebuffer(GL_FRAMEBUFFER, 0); glViewport(0, 0, winW, winH);
  glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
  p_glUseProgram(postProg);
  p_glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, sceneTex); p_glUniform1i(U(postProg, "uTex"), 0);
  p_glActiveTexture(GL_TEXTURE0 + 1); glBindTexture(GL_TEXTURE_2D, titleTex); p_glUniform1i(U(postProg, "uTitle"), 1);
  p_glActiveTexture(GL_TEXTURE0 + 2); glBindTexture(GL_TEXTURE_2D, codesTex); p_glUniform1i(U(postProg, "uCodes"), 2);
  p_glActiveTexture(GL_TEXTURE0);
  flash = shot.cutFx == 1 && k == 0;
  p_glUniform1f(U(postProg, "uFrame"), fr); p_glUniform1f(U(postProg, "uCutK"), (float)k);
  p_glUniform1f(U(postProg, "uCutFx"), (float)shot.cutFx); p_glUniform1f(U(postProg, "uExpo"), shot.expo);
  p_glUniform1f(U(postProg, "uWig"), TITLE_WIGGLE); p_glUniform1f(U(postProg, "uTitleInv"), TITLE_INVERT ? 1.f : 0.f);
  p_glUniform3fv(U(postProg, "uTitleCol"), 1, TITLE_COLOR); p_glUniform3fv(U(postProg, "uTitleHalo"), 1, TITLE_HALO);
  p_glUniform1f(U(postProg, "uTitleOn"), (shot.id == TITLE_SCENE && !flash) ? 1.f : 0.f);
  p_glUniform1f(U(postProg, "uCodesOn"), (shot.codes && !flash) ? 1.f : 0.f);
  for (i = 0; i < nviews; i++) {
    int bw, bh; const View *v = &views[i];
    letterboxed(v->w, v->h, &bw, &bh);
    glViewport(v->x, v->y, v->w, v->h);
    p_glUniform4f(U(postProg, "uBox"), (float)(v->x + (v->w - bw) / 2), (float)(v->y + (v->h - bh) / 2), (float)bw, (float)bh);
    p_glUniform2f(U(postProg, "uCodeOff"), (float)((R() - .5) * 1.5 / bw), (float)((R() - .5) * 1.5 / bh));
    glDrawArrays(GL_TRIANGLES, 0, 3);
  }
  return 1;
}

static void save_bmp(const char *path, int w, int h) {
  int row = (w * 3 + 3) & ~3, y; DWORD size = 54 + (DWORD)row * h; unsigned char hd[54] = {'B', 'M'};
  unsigned char *px = (unsigned char *)calloc(1, (size_t)row * h); FILE *f;
  glPixelStorei(GL_PACK_ALIGNMENT, 4); glReadBuffer(GL_BACK); glReadPixels(0, 0, w, h, GL_BGR_FMT, GL_UNSIGNED_BYTE, px);
  f = fopen(path, "wb");
  if (f) {
    memcpy(hd + 2, &size, 4); hd[10] = 54; hd[14] = 40; memcpy(hd + 18, &w, 4); memcpy(hd + 22, &h, 4); hd[26] = 1; hd[28] = 24;
    fwrite(hd, 1, 54, f); for (y = 0; y < h; y++) fwrite(px + (size_t)y * row, 1, row, f);
    fprintf(f, "\nGL %s | %s", (const char *)glGetString(GL_VERSION), (const char *)glGetString(GL_RENDERER)); fclose(f);
  }
  free(px);
}


/* ======================= Win32 ======================= */
static int sized, winW, winH, have_pt; static POINT start_pt; static DWORD started;

static void close_saver(HWND hwnd) {
  if (GetTickCount() - started > 700) DestroyWindow(hwnd);     /* ignore the jitter that arrives while starting */
}
static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
  int saver = g_mode == 's';
  switch (msg) {
  case WM_DESTROY: PostQuitMessage(0); return 0;
  case WM_ERASEBKGND: return 1;
  case WM_SIZE: winW = LOWORD(lp); winH = HIWORD(lp); sized = 1; break;
  case WM_SETCURSOR: if (saver) { SetCursor(NULL); return 1; } break;
  case WM_SYSCOMMAND: if (saver && ((wp & 0xFFF0) == SC_SCREENSAVE || (wp & 0xFFF0) == SC_MONITORPOWER)) return 0; break;
  case WM_KEYDOWN: case WM_SYSKEYDOWN:
    if (saver) { close_saver(hwnd); return 0; }
    if (wp == VK_ESCAPE) { DestroyWindow(hwnd); return 0; }    /* Esc in windowed mode */
    break;
  case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN:
    if (saver) { close_saver(hwnd); return 0; }
    break;
  case WM_MOUSEMOVE:
    if (saver) {
      POINT pt; GetCursorPos(&pt);
      if (!have_pt) { start_pt = pt; have_pt = 1; }
      else if (abs(pt.x - start_pt.x) > 4 || abs(pt.y - start_pt.y) > 4) close_saver(hwnd);
    }
    break;
  case WM_ACTIVATEAPP: if (saver && !wp) close_saver(hwnd); break;
  }
  return DefWindowProcW(hwnd, msg, wp, lp);
}

static RECT mons[MAX_VIEWS]; static int nmons;
static BOOL CALLBACK mon_cb(HMONITOR m, HDC dc, LPRECT r, LPARAM lp) {
  (void)m; (void)dc; (void)lp;
  if (nmons < MAX_VIEWS) mons[nmons++] = *r;
  return TRUE;
}

/* first argument: /s, /p <hwnd>, /p:<hwnd>, /c, /c:<hwnd>, /w  (anything else means settings) */
static int parse_args(const char *cmd, HWND *parent) {
  char flag; const char *c = cmd; unsigned long long h = 0;
  *parent = NULL;
  while (*c == ' ' || *c == '"') c++;
  if ((*c != '/' && *c != '-') || !c[1]) return 'c';
  flag = (char)(c[1] | 0x20); c += 2;
  while (*c == ':' || *c == ' ') c++;
  if (*c >= '0' && *c <= '9') h = _strtoui64(c, NULL, 10);
  switch (flag) {
  case 's': return 's';
  case 'p': case 'l': if (!h) return 'x'; *parent = (HWND)(UINT_PTR)h; return 'p';
  case 'w': return 'w';
  case 'c': *parent = (HWND)(UINT_PTR)h; return 'c';
  }
  return 'c';
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show) {
  static const PIXELFORMATDESCRIPTOR pfd0 = { sizeof(PIXELFORMATDESCRIPTOR), 1,
    PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 32,
    0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 24, 0, 0, PFD_MAIN_PLANE, 0, 0, 0, 0 };
  WNDCLASSEXW wc; HWND parent, hwnd = NULL; HDC hdc; HGLRC ctx; View vs[MAX_VIEWS]; int nvs = 0, pf, quit = 0, i; MSG m; RECT rc;
  LARGE_INTEGER seedq; double shot_at = 3.0; const char *sc;
  (void)prev; (void)show;
  g_mode = parse_args(cmd, &parent);
  if (g_mode == 'x') return 0;                               /* preview requested without a window to draw in */
  if (g_mode == 'c') {
    MessageBoxW(parent, L"Light Leak screensaver\n\nThere are no settings to change.", L"Light Leak", MB_OK | MB_ICONINFORMATION);
    return 0;
  }
  if (g_mode == 'w') g_selftest = getenv("LIGHTLEAK_SELFTEST");
  if (g_mode == 'w' && (sc = getenv("LIGHTLEAK_SCENE")) != NULL) { forced_scene = atoi(sc); if (forced_scene >= NUM_SCENES) forced_scene = NUM_SCENES - 1; }   /* like --scene N on Linux */
  SetProcessDPIAware();
  QueryPerformanceCounter(&seedq);
  srand((unsigned)(seedq.QuadPart ^ GetTickCount() ^ (GetCurrentProcessId() << 12)));
  started = GetTickCount();
  memset(&wc, 0, sizeof wc);
  wc.cbSize = sizeof wc; wc.style = CS_OWNDC; wc.lpfnWndProc = wnd_proc; wc.hInstance = inst;
  wc.hCursor = LoadCursor(NULL, IDC_ARROW); wc.lpszClassName = L"LightLeakSaver";
  RegisterClassExW(&wc);

  if (g_mode == 's') {                                       /* one window across the whole desktop, one view per monitor */
    int x = GetSystemMetrics(SM_XVIRTUALSCREEN), y = GetSystemMetrics(SM_YVIRTUALSCREEN);
    int w = GetSystemMetrics(SM_CXVIRTUALSCREEN), h = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    EnumDisplayMonitors(NULL, NULL, mon_cb, 0);
    for (i = 0; i < nmons; i++) {
      vs[nvs].x = mons[i].left - x; vs[nvs].y = h - (mons[i].bottom - y);
      vs[nvs].w = mons[i].right - mons[i].left; vs[nvs].h = mons[i].bottom - mons[i].top; nvs++;
    }
    if (!nvs) { vs[0].x = 0; vs[0].y = 0; vs[0].w = w; vs[0].h = h; nvs = 1; }
    hwnd = CreateWindowExW(WS_EX_TOPMOST, wc.lpszClassName, L"Light Leak", WS_POPUP | WS_VISIBLE, x, y, w, h, NULL, NULL, inst, NULL);
    winW = w; winH = h;
    SetForegroundWindow(hwnd);
  } else if (g_mode == 'p') {
    GetClientRect(parent, &rc);
    hwnd = CreateWindowExW(0, wc.lpszClassName, L"Light Leak", WS_CHILD | WS_VISIBLE, 0, 0, rc.right, rc.bottom, parent, NULL, inst, NULL);
    winW = rc.right; winH = rc.bottom;
  } else {                                                   /* windowed test mode */
    hwnd = CreateWindowExW(0, wc.lpszClassName, L"Light Leak", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 1296, 580, NULL, NULL, inst, NULL);
    if (hwnd) { GetClientRect(hwnd, &rc); winW = rc.right; winH = rc.bottom; }
  }
  if (!hwnd) fail("Could not create the screensaver window.");
  if (g_mode != 's') { vs[0].x = 0; vs[0].y = 0; vs[0].w = winW; vs[0].h = winH; nvs = 1; }
  sized = 0;

  hdc = GetDC(hwnd);
  pf = ChoosePixelFormat(hdc, &pfd0);
  if (!pf) fail("No OpenGL pixel format available.");
  SetPixelFormat(hdc, pf, &pfd0);
  ctx = wglCreateContext(hdc);
  if (!ctx || !wglMakeCurrent(hdc, ctx)) fail("Could not create an OpenGL context. Please update your graphics driver.");
  init_gl(vs, nvs);

  while (!quit) {
    while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) {
      if (m.message == WM_QUIT) { quit = 1; break; }
      TranslateMessage(&m); DispatchMessageW(&m);
    }
    if (quit) break;
    if (g_mode == 'p' && !IsWindow(parent)) break;
    if (sized && g_mode == 'w' && winW > 0 && winH > 0) { View v; v.x = 0; v.y = 0; v.w = winW; v.h = winH; sized = 0; setup_views(&v, 1); }
    if (render(winW, winH)) {
      if (g_selftest && now_s() > shot_at) { save_bmp(g_selftest, winW, winH); break; }   /* build check: save a frame and quit */
      SwapBuffers(hdc);
    } else Sleep(3);
  }
  return 0;
}
