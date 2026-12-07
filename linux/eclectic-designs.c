/*
 * Eclectic Designs screensaver — Linux / XScreenSaver build (C + GLX, no GL headers needed)
 *
 *   eclectic-designs                 run in a window (Esc or q to quit)
 *   eclectic-designs --fullscreen    run fullscreen (Esc or q to quit)
 *   eclectic-designs --root          draw into the XScreenSaver window ($XSCREENSAVER_WINDOW) or the root window
 *   eclectic-designs --window-id ID  draw into an existing X window (used by XScreenSaver's preview)
 *
 * Build:  make        (needs gcc, libX11 and libGL — present on any desktop Linux)
 */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <math.h>
#include <time.h>
#include <unistd.h>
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

/* ---- minimal OpenGL / GLX declarations ---- */
typedef unsigned int GLenum, GLuint, GLbitfield; typedef int GLint, GLsizei; typedef float GLfloat;
typedef char GLchar; typedef unsigned char GLubyte, GLboolean; typedef ptrdiff_t GLsizeiptr; typedef void GLvoid;
#define GL_TEXTURE_2D 0x0DE1
#define GL_RGBA 0x1908
#define GL_UNSIGNED_BYTE 0x1401
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_LINEAR 0x2601
#define GL_CLAMP_TO_EDGE 0x812F
#define GL_TRIANGLES 0x0004
#define GL_COLOR_BUFFER_BIT 0x4000
#define GL_FLOAT 0x1406
#define GL_ARRAY_BUFFER 0x8892
#define GL_STATIC_DRAW 0x88E4
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_VERTEX_SHADER 0x8B31
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_FRAMEBUFFER 0x8D40
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_TEXTURE0 0x84C0
#define GL_UNPACK_ALIGNMENT 0x0CF5
extern void glViewport(GLint, GLint, GLsizei, GLsizei);
extern void glGenTextures(GLsizei, GLuint *);
extern void glDeleteTextures(GLsizei, const GLuint *);
extern void glBindTexture(GLenum, GLuint);
extern void glTexImage2D(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const GLvoid *);
extern void glTexParameteri(GLenum, GLenum, GLint);
extern void glDrawArrays(GLenum, GLint, GLsizei);
extern void glClear(GLbitfield);
extern void glClearColor(GLfloat, GLfloat, GLfloat, GLfloat);
extern void glPixelStorei(GLenum, GLint);
extern const GLubyte *glGetString(GLenum);
typedef struct __GLXcontextRec *GLXContext;
extern XVisualInfo *glXChooseVisual(Display *, int, int *);
extern GLXContext glXCreateContext(Display *, XVisualInfo *, GLXContext, Bool);
extern Bool glXMakeCurrent(Display *, Drawable, GLXContext);
extern void glXSwapBuffers(Display *, Drawable);
extern void (*glXGetProcAddressARB(const GLubyte *))(void);
#define GLX_RGBA 4
#define GLX_DOUBLEBUFFER 5
#define GLX_RED_SIZE 8
#define GLX_GREEN_SIZE 9
#define GLX_BLUE_SIZE 10

#define GLFUNCS \
  X(GLuint, glCreateShader, (GLenum)) \
  X(void, glShaderSource, (GLuint, GLsizei, const GLchar **, const GLint *)) \
  X(void, glCompileShader, (GLuint)) \
  X(void, glGetShaderiv, (GLuint, GLenum, GLint *)) \
  X(void, glGetShaderInfoLog, (GLuint, GLsizei, GLsizei *, GLchar *)) \
  X(GLuint, glCreateProgram, (void)) \
  X(void, glAttachShader, (GLuint, GLuint)) \
  X(void, glBindAttribLocation, (GLuint, GLuint, const GLchar *)) \
  X(void, glLinkProgram, (GLuint)) \
  X(void, glGetProgramiv, (GLuint, GLenum, GLint *)) \
  X(void, glGetProgramInfoLog, (GLuint, GLsizei, GLsizei *, GLchar *)) \
  X(void, glUseProgram, (GLuint)) \
  X(GLint, glGetUniformLocation, (GLuint, const GLchar *)) \
  X(void, glUniform1f, (GLint, GLfloat)) \
  X(void, glUniform2f, (GLint, GLfloat, GLfloat)) \
  X(void, glUniform3fv, (GLint, GLsizei, const GLfloat *)) \
  X(void, glUniform4f, (GLint, GLfloat, GLfloat, GLfloat, GLfloat)) \
  X(void, glUniform4fv, (GLint, GLsizei, const GLfloat *)) \
  X(void, glUniform1i, (GLint, GLint)) \
  X(void, glGenBuffers, (GLsizei, GLuint *)) \
  X(void, glBindBuffer, (GLenum, GLuint)) \
  X(void, glBufferData, (GLenum, GLsizeiptr, const void *, GLenum)) \
  X(void, glEnableVertexAttribArray, (GLuint)) \
  X(void, glVertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void *)) \
  X(void, glGenFramebuffers, (GLsizei, GLuint *)) \
  X(void, glDeleteFramebuffers, (GLsizei, const GLuint *)) \
  X(void, glBindFramebuffer, (GLenum, GLuint)) \
  X(void, glFramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint)) \
  X(void, glActiveTexture, (GLenum))
#define X(ret, name, args) static ret (*p_##name) args;
GLFUNCS
#undef X

static void load_gl(void) {
#define X(ret, name, args) p_##name = (ret (*) args)glXGetProcAddressARB((const GLubyte *)#name); \
  if (!p_##name) { fprintf(stderr, "eclectic-designs: OpenGL function %s missing\n", #name); exit(1); }
  GLFUNCS
#undef X
}

/* ---- helpers ---- */
static double now_s(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
static double R(void) { return rand() / (RAND_MAX + 1.0); }
static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

static GLuint compile(GLenum type, const char *src) {
  GLuint s = p_glCreateShader(type); GLint ok = 0; char log[4096];
  p_glShaderSource(s, 1, &src, NULL); p_glCompileShader(s); p_glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) { p_glGetShaderInfoLog(s, sizeof log, NULL, log); fprintf(stderr, "shader error:\n%s\n", log); exit(1); }
  return s;
}
static GLuint program(const char *fs) {
  GLuint p = p_glCreateProgram(); GLint ok = 0; char log[4096];
  p_glAttachShader(p, compile(GL_VERTEX_SHADER, VERT_SRC)); p_glAttachShader(p, compile(GL_FRAGMENT_SHADER, fs));
  p_glBindAttribLocation(p, 0, "a"); p_glLinkProgram(p); p_glGetProgramiv(p, GL_LINK_STATUS, &ok);
  if (!ok) { p_glGetProgramInfoLog(p, sizeof log, NULL, log); fprintf(stderr, "link error:\n%s\n", log); exit(1); }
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
static GLuint sceneProg, postProg, sceneTex, fbo, titleTex, codesTex;
static int winW, winH, sw, sh, box[4], codesW, codesH;
static void resize_gl(int w, int h) {
  winW = w; winH = h;
  int bw = w, bh = h;
  if (LETTERBOX) { const double ar = 2.39; if ((double)bw / bh > ar) bw = (int)lround(bh * ar); else bh = (int)lround(bw / ar); }
  if (bw < 2) { bw = 2; }
  if (bh < 2) { bh = 2; }
  box[0] = (w - bw) / 2; box[1] = (h - bh) / 2; box[2] = bw; box[3] = bh;
  sw = (int)(bw * RENDER_SCALE); sh = (int)(bh * RENDER_SCALE); if (sw < 2) sw = 2; if (sh < 2) sh = 2;
  if (sceneTex) { glDeleteTextures(1, &sceneTex); }
  if (fbo) { p_glDeleteFramebuffers(1, &fbo); }
  glGenTextures(1, &sceneTex); glBindTexture(GL_TEXTURE_2D, sceneTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, sw, sh, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL); tex_params();
  p_glGenFramebuffers(1, &fbo); p_glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, sceneTex, 0);
  p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
  int tw, th; unsigned char *t = build_title(bw, bh, &tw, &th); upload_rgba(titleTex, tw, th, t); free(t);
  codesW = bw / 2 > 2 ? bw / 2 : 2; codesH = bh / 2 > 2 ? bh / 2 : 2;
  if (have_shot) { unsigned char *c = build_codes(codesW, codesH); upload_rgba(codesTex, codesW, codesH, c); free(c); }
}
static void init_gl(int w, int h) {
  load_gl();
  sceneProg = program(SCENE_SRC); postProg = program(POST_SRC);
  static const float tri[] = {-1, -1, 3, -1, -1, 3};
  GLuint vb; p_glGenBuffers(1, &vb); p_glBindBuffer(GL_ARRAY_BUFFER, vb);
  p_glBufferData(GL_ARRAY_BUFFER, sizeof tri, tri, GL_STATIC_DRAW);
  p_glEnableVertexAttribArray(0); p_glVertexAttribPointer(0, 2, GL_FLOAT, 0, 0, 0);
  glGenTextures(1, &titleTex); glGenTextures(1, &codesTex);
  resize_gl(w, h);
}
static long lastF = -1; static double t0;
static int render(void) {   /* returns 1 if a new film frame was drawn */
  double T = now_s() - t0; long F = (long)floor(T * FILM_FPS);
  if (F == lastF) return 0;
  lastF = F; double Tq = (double)F / FILM_FPS;
  if (!have_shot || Tq - shot.start >= shot.dur) {
    new_shot(Tq);
    unsigned char *c = build_codes(codesW, codesH); upload_rgba(codesTex, codesW, codesH, c); free(c);
  }
  double age = Tq - shot.start; int k = (int)lround(age * FILM_FPS);
  float fr = (float)(F % 997);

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
  p_glUniform4f(U(postProg, "uBox"), (float)box[0], (float)box[1], (float)box[2], (float)box[3]);
  p_glUniform1f(U(postProg, "uFrame"), fr); p_glUniform1f(U(postProg, "uCutK"), (float)k);
  p_glUniform1f(U(postProg, "uCutFx"), (float)shot.cutFx); p_glUniform1f(U(postProg, "uExpo"), shot.expo);
  p_glUniform1f(U(postProg, "uWig"), TITLE_WIGGLE); p_glUniform1f(U(postProg, "uTitleInv"), TITLE_INVERT ? 1.f : 0.f);
  p_glUniform3fv(U(postProg, "uTitleCol"), 1, TITLE_COLOR); p_glUniform3fv(U(postProg, "uTitleHalo"), 1, TITLE_HALO);
  int flash = shot.cutFx == 1 && k == 0;
  p_glUniform1f(U(postProg, "uTitleOn"), (shot.id == TITLE_SCENE && !flash) ? 1.f : 0.f);
  p_glUniform1f(U(postProg, "uCodesOn"), (shot.codes && !flash) ? 1.f : 0.f);
  p_glUniform2f(U(postProg, "uCodeOff"), (float)((R() - .5) * 1.5 / box[2]), (float)((R() - .5) * 1.5 / box[3]));
  glDrawArrays(GL_TRIANGLES, 0, 3);
  return 1;
}

/* ======================= X11 window handling ======================= */
static unsigned long parse_id(const char *s) { return strtoul(s, NULL, 0); }
int main(int argc, char **argv) {
  int use_root = 0, fullscreen = 0; Window target = 0;
  for (int i = 1; i < argc; i++) {
    const char *a = argv[i]; if (a[0] == '-' && a[1] == '-') a++;
    if (!strcmp(a, "-root")) use_root = 1;
    else if (!strcmp(a, "-fullscreen") || !strcmp(a, "-f")) fullscreen = 1;
    else if (!strcmp(a, "-window-id") && i + 1 < argc) target = parse_id(argv[++i]);
    else if (!strcmp(a, "-scene") && i + 1 < argc) forced_scene = atoi(argv[++i]);
    else if (!strcmp(a, "-window")) {}
    else if (!strcmp(a, "-h") || !strcmp(a, "-help")) {
      printf("usage: %s [--root | --window-id ID | --fullscreen] [--scene N]\n", argv[0]); return 0;
    }
  }
  Display *dpy = XOpenDisplay(NULL);
  if (!dpy) { fprintf(stderr, "eclectic-designs: cannot open X display\n"); return 1; }
  int scr = DefaultScreen(dpy);
  if (!target && use_root) { const char *e = getenv("XSCREENSAVER_WINDOW"); target = e ? parse_id(e) : RootWindow(dpy, scr); }
  int attrs[] = {GLX_RGBA, GLX_DOUBLEBUFFER, GLX_RED_SIZE, 8, GLX_GREEN_SIZE, 8, GLX_BLUE_SIZE, 8, None};
  XVisualInfo *vi = glXChooseVisual(dpy, scr, attrs);
  if (!vi) { fprintf(stderr, "eclectic-designs: no double-buffered OpenGL visual available\n"); return 1; }
  XSetWindowAttributes swa; memset(&swa, 0, sizeof swa);
  swa.colormap = XCreateColormap(dpy, RootWindow(dpy, vi->screen), vi->visual, AllocNone);
  swa.background_pixel = BlackPixel(dpy, scr); swa.border_pixel = 0;
  swa.event_mask = StructureNotifyMask | KeyPressMask | ExposureMask;
  int w = 1280, h = 536; Window parent = RootWindow(dpy, scr), win;
  if (target) {   /* draw inside an existing window: a GL child window that tracks its size */
    XWindowAttributes pa; XGetWindowAttributes(dpy, target, &pa); w = pa.width; h = pa.height; parent = target;
    swa.event_mask = StructureNotifyMask | ExposureMask;
  } else if (fullscreen) { w = DisplayWidth(dpy, scr); h = DisplayHeight(dpy, scr); }
  win = XCreateWindow(dpy, parent, 0, 0, w, h, 0, vi->depth, InputOutput, vi->visual,
                      CWColormap | CWBorderPixel | CWBackPixel | CWEventMask, &swa);
  Atom wmDelete = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
  if (!target) {
    XStoreName(dpy, win, "Eclectic Designs");
    XSetWMProtocols(dpy, win, &wmDelete, 1);
    if (fullscreen) {
      Atom st = XInternAtom(dpy, "_NET_WM_STATE", False), fs = XInternAtom(dpy, "_NET_WM_STATE_FULLSCREEN", False);
      XChangeProperty(dpy, win, st, XA_ATOM, 32, PropModeReplace, (unsigned char *)&fs, 1);
      static char nodata[8] = {0}; XColor black = {0};
      Pixmap bm = XCreateBitmapFromData(dpy, win, nodata, 8, 8);
      Cursor blank = XCreatePixmapCursor(dpy, bm, bm, &black, &black, 0, 0); XDefineCursor(dpy, win, blank);
    }
  }
  XMapRaised(dpy, win);
  GLXContext ctx = glXCreateContext(dpy, vi, NULL, True);
  if (!ctx || !glXMakeCurrent(dpy, win, ctx)) { fprintf(stderr, "eclectic-designs: cannot create OpenGL context\n"); return 1; }
  srand((unsigned)time(NULL) ^ (unsigned)getpid());
  init_gl(w, h);
  t0 = now_s();
  long frames = 0;
  for (;;) {
    while (XPending(dpy)) {
      XEvent ev; XNextEvent(dpy, &ev);
      if (ev.type == ConfigureNotify && ev.xconfigure.window == win && (ev.xconfigure.width != winW || ev.xconfigure.height != winH))
        resize_gl(ev.xconfigure.width, ev.xconfigure.height);
      else if (ev.type == KeyPress && !target) {
        KeySym ks = XLookupKeysym(&ev.xkey, 0); if (ks == XK_Escape || ks == XK_q) return 0;
      } else if (ev.type == ClientMessage && (Atom)ev.xclient.data.l[0] == wmDelete) return 0;
    }
    if (render()) {
      glXSwapBuffers(dpy, win);
      if (target && ++frames % 12 == 0) {   /* follow the host window's size */
        XWindowAttributes pa;
        if (!XGetWindowAttributes(dpy, target, &pa)) return 0;
        if (pa.width != winW || pa.height != winH) XResizeWindow(dpy, win, pa.width, pa.height);
      }
    } else usleep(3000);
  }
}
