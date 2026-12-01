/*
 * =====================================================================
 *   HIGHWAY RUSH  -  2D Active Graphics Car Racing Game
 * ---------------------------------------------------------------------
 *   Language : C++11
 *   Graphics : OpenGL (fixed-function pipeline) + GLU + GLUT/freeglut
 *   Build    : g++ main.cpp -o highway_rush -lglut -lGLU -lGL
 * ---------------------------------------------------------------------
 *   Computer graphics concepts used in this project
 *     1. Output primitives   : lines, triangles, quads, polygons, fans
 *     2. Circle generation   : parametric form  x = r cos(t), y = r sin(t)
 *     3. 2D transformations  : translation, rotation, scaling using
 *                              glTranslatef / glRotatef / glScalef and
 *                              the matrix stack (glPushMatrix/glPopMatrix)
 *     4. Animation           : timer callback + delta-time based motion
 *     5. Colour & blending   : alpha transparency, gradients, additive
 *                              blending for lights (night mode)
 *     6. Interaction         : keyboard (normal keys + arrow keys)
 *     7. Collision detection : axis-aligned bounding boxes (AABB)
 *     8. Particle system     : explosion, smoke, exhaust and sparkles
 *     9. Text rendering      : GLUT bitmap fonts and stroke fonts
 * =====================================================================
 */

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>
#include <fstream>
#include <algorithm>

#ifdef _WIN32
  #include <windows.h>
#endif
#ifdef __APPLE__
  #define GL_SILENCE_DEPRECATION
  #include <GLUT/glut.h>
#else
  #include <GL/glut.h>
#endif

#ifndef GL_MULTISAMPLE
  #define GL_MULTISAMPLE 0x809D
#endif

// =====================================================================
//  1. CONFIGURATION   (edit your name / ID before submitting)
// =====================================================================
static const char* DEVELOPER_NAME = "Anirban Islam Emon";
static const char* STUDENT_ID     = "ID: 242311202";
static const char* SECTION        = "Section: F";

static const int   WIN_W = 1000;               // logical canvas width
static const int   WIN_H = 700;                // logical canvas height
static const float PI    = 3.14159265358979f;

static const float ROAD_LEFT  = 300.0f;
static const float ROAD_RIGHT = 700.0f;
static const float ROAD_W     = ROAD_RIGHT - ROAD_LEFT;
static const int   LANES      = 3;
static const float LANE_W     = ROAD_W / LANES;

static const float POINTS_PER_LEVEL = 400.0f;
static const int   MAX_LEVEL        = 10;
static const float GAUGE_MAX_KMH    = 320.0f;
static const float LAMP_GAP         = 420.0f;
static const float MARK_PERIOD      = 1000.0f;
static const char* SCORE_FILE       = "highscore.dat";

// =====================================================================
//  2. COLOUR PALETTE  (slate UI + teal accent + muted natural tones)
// =====================================================================
namespace Pal {
    // interface
    const unsigned BG          = 0x0B1220;
    const unsigned PANEL       = 0x0F172A;
    const unsigned PANEL_LIGHT = 0x1E293B;
    const unsigned PANEL_LINE  = 0x334155;
    const unsigned TEXT        = 0xF1F5F9;
    const unsigned TEXT_MUTED  = 0x94A3B8;
    const unsigned ACCENT      = 0x2DD4BF;   // teal
    const unsigned ACCENT_DARK = 0x0F766E;
    const unsigned AMBER       = 0xF59E0B;
    const unsigned DANGER      = 0xEF4444;
    const unsigned SUCCESS     = 0x22C55E;

    // environment
    const unsigned GRASS_A     = 0x3D6B4F;
    const unsigned GRASS_B     = 0x386348;
    const unsigned ASPHALT     = 0x343B46;
    const unsigned ASPHALT_EDGE= 0x2A3039;
    const unsigned SHOULDER    = 0x4B5563;
    const unsigned LANE_MARK   = 0xE5E7EB;
    const unsigned EDGE_LINE   = 0xF8FAFC;
    const unsigned CURB_RED    = 0xC0392B;
    const unsigned CURB_WHITE  = 0xECF0F1;
    const unsigned TREE_DARK   = 0x1E4D36;
    const unsigned TREE_MID    = 0x2D6A4F;
    const unsigned TREE_LIGHT  = 0x40916C;
    const unsigned PINE_DARK   = 0x163828;
    const unsigned PINE_LIGHT  = 0x2B5F45;
    const unsigned ROCK        = 0x94A3B8;
    const unsigned ROCK_DARK   = 0x64748B;
    const unsigned LAMP_POLE   = 0x475569;
    const unsigned LAMP_LIGHT  = 0xFEF3C7;
    const unsigned NIGHT       = 0x050A1A;

    // vehicles
    const unsigned PLAYER      = 0x0EA5E9;   // sky blue
    const unsigned GLASS       = 0x1E293B;
    const unsigned TIRE        = 0x111827;
    const unsigned HEADLIGHT   = 0xFEF9C3;
    const unsigned TAILLIGHT   = 0xDC2626;
    const unsigned TRAFFIC[]   = { 0xE11D48, 0xF59E0B, 0x8B5CF6, 0xE2E8F0, 0xF97316, 0x10B981 };
    const unsigned CARGO[]     = { 0xCBD5E1, 0x64748B, 0xD6D3D1 };

    // pickups
    const unsigned COIN        = 0xFBBF24;
    const unsigned COIN_EDGE   = 0xD97706;
    const unsigned COIN_SHINE  = 0xFDE68A;
    const unsigned FUEL        = 0xDC2626;
    const unsigned FUEL_DARK   = 0x991B1B;
}

// =====================================================================
//  3. GAME DATA
// =====================================================================
enum GameState  { MENU, COUNTDOWN, PLAYING, PAUSED, CRASHING, GAME_OVER };
enum VehicleType{ SEDAN, TRUCK };
enum PickupType { COIN, FUEL_CAN };
enum PropType   { TREE, PINE, BUSH, ROCK };

struct Vehicle  { float x, y, w, h; int type; unsigned body, cargo; };
struct Pickup   { float x, y, phase; int type; };
struct Prop     { float x, y, size, rot; int type; };
struct RoadMark { float x, y, len; int type; };
struct Particle { float x, y, vx, vy, life, maxLife, size, grow, alpha; unsigned color; bool additive; };
struct Player   { float x, y, w, h, tilt; };

static GameState state  = MENU;
static Player    player = { 0.0f, 120.0f, 52.0f, 94.0f, 0.0f };

static std::vector<Vehicle>  traffic;
static std::vector<Pickup>   pickups;
static std::vector<Prop>     props;
static std::vector<RoadMark> roadMarks;
static std::vector<Particle> particles;

static float  speed = 0.0f, cruiseSpeed = 420.0f, trafficSpeed = 176.0f;
static float  score = 0.0f, distanceTravelled = 0.0f, fuel = 100.0f;
static int    coins = 0, level = 1, highScore = 0;
static bool   newRecord = false;

static double roadScroll = 0.0;          // total scrolled distance (pixels)
static float  globalTime = 0.0f;
static float  trafficAccum = 0.0f, coinAccum = 0.0f, fuelAccum = 0.0f;
static float  exhaustTimer = 0.0f, smokeTimer = 0.0f;
static float  countdown = 0.0f, goTimer = 0.0f, levelBanner = 0.0f;
static float  shakeTime = 0.0f, stateTimer = 0.0f, crashSpin = 0.0f;
static bool   exploded = false;
static std::string gameOverReason;

static bool holdLeft = false, holdRight = false, holdUp = false, holdDown = false;
static bool nightMode = false, fullscreen = false;
static int  lastTick = 0;

// =====================================================================
//  4. SMALL UTILITIES
// =====================================================================
static float frand(float a, float b) { return a + (b - a) * (std::rand() / (float)RAND_MAX); }
static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

static float laneCenter(int lane) { return ROAD_LEFT + LANE_W * (lane + 0.5f); }
static int   laneOf(float x) {
    int l = (int)((x - ROAD_LEFT) / LANE_W);
    return l < 0 ? 0 : (l >= LANES ? LANES - 1 : l);
}

static void setColor(unsigned hex, float a = 1.0f) {
    glColor4f(((hex >> 16) & 0xFF) / 255.0f, ((hex >> 8) & 0xFF) / 255.0f, (hex & 0xFF) / 255.0f, a);
}

// multiply a colour's brightness (f < 1 darker, f > 1 lighter)
static unsigned shade(unsigned hex, float f) {
    int r = (int)(((hex >> 16) & 0xFF) * f);
    int g = (int)(((hex >> 8) & 0xFF) * f);
    int b = (int)((hex & 0xFF) * f);
    r = std::min(255, std::max(0, r));
    g = std::min(255, std::max(0, g));
    b = std::min(255, std::max(0, b));
    return (unsigned)((r << 16) | (g << 8) | b);
}

// linear interpolation between two colours
static unsigned mixColor(unsigned a, unsigned b, float t) {
    int ar = (a >> 16) & 0xFF, ag = (a >> 8) & 0xFF, ab = a & 0xFF;
    int br = (b >> 16) & 0xFF, bg = (b >> 8) & 0xFF, bb = b & 0xFF;
    int r = (int)(ar + (br - ar) * t), g = (int)(ag + (bg - ag) * t), bl = (int)(ab + (bb - ab) * t);
    return (unsigned)((r << 16) | (g << 8) | bl);
}

// =====================================================================
//  5. DRAWING PRIMITIVES
// =====================================================================
static void drawRect(float x, float y, float w, float h) {
    glBegin(GL_QUADS);
        glVertex2f(x, y);     glVertex2f(x + w, y);
        glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();
}

// circle using the parametric equation, drawn as a triangle fan
static void drawCircle(float cx, float cy, float r, int seg = 36) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= seg; ++i) {
        float t = 2.0f * PI * i / seg;
        glVertex2f(cx + r * cosf(t), cy + r * sinf(t));
    }
    glEnd();
}

// radial gradient circle: opaque centre fading to transparent edge
static void drawGlow(float cx, float cy, float r, unsigned color, float alphaCenter, int seg = 40) {
    glBegin(GL_TRIANGLE_FAN);
    setColor(color, alphaCenter);
    glVertex2f(cx, cy);
    setColor(color, 0.0f);
    for (int i = 0; i <= seg; ++i) {
        float t = 2.0f * PI * i / seg;
        glVertex2f(cx + r * cosf(t), cy + r * sinf(t));
    }
    glEnd();
}

// thick arc (ring segment) between two angles in degrees
static void drawArc(float cx, float cy, float r, float thick, float aDeg0, float aDeg1, int seg = 60) {
    float lo = std::min(aDeg0, aDeg1), hi = std::max(aDeg0, aDeg1);
    float rin = r - thick * 0.5f, rout = r + thick * 0.5f;
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= seg; ++i) {
        float t = (lo + (hi - lo) * i / seg) * PI / 180.0f;
        glVertex2f(cx + rin * cosf(t),  cy + rin * sinf(t));
        glVertex2f(cx + rout * cosf(t), cy + rout * sinf(t));
    }
    glEnd();
}

// star-shaped polygon (used for pine trees seen from above)
static void drawStar(float cx, float cy, float rOut, float rIn, int points, float rotDeg) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= points * 2; ++i) {
        float t = (rotDeg + 180.0f * i / points) * PI / 180.0f;
        float r = (i % 2 == 0) ? rOut : rIn;
        glVertex2f(cx + r * cosf(t), cy + r * sinf(t));
    }
    glEnd();
}

// emits the outline of a rounded rectangle (counter-clockwise)
static void roundedRectPath(float x, float y, float w, float h, float r, int seg) {
    r = std::min(r, std::min(w, h) * 0.5f);
    const float cxs[4] = { x + w - r, x + r,     x + r, x + w - r };
    const float cys[4] = { y + h - r, y + h - r, y + r, y + r     };
    for (int c = 0; c < 4; ++c)
        for (int i = 0; i <= seg; ++i) {
            float t = (c * 90.0f + 90.0f * i / seg) * PI / 180.0f;
            glVertex2f(cxs[c] + r * cosf(t), cys[c] + r * sinf(t));
        }
}

static void drawRoundedRect(float x, float y, float w, float h, float r, int seg = 6) {
    if (w <= 0.0f || h <= 0.0f) return;
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x + w * 0.5f, y + h * 0.5f);
    roundedRectPath(x, y, w, h, r, seg);
    r = std::min(r, std::min(w, h) * 0.5f);
    glVertex2f(x + w, y + h - r);           // close the fan
    glEnd();
}

static void drawRoundedRectOutline(float x, float y, float w, float h, float r, float lineW = 1.0f) {
    glLineWidth(lineW);
    glBegin(GL_LINE_LOOP);
    roundedRectPath(x, y, w, h, r, 6);
    glEnd();
    glLineWidth(1.0f);
}

// =====================================================================
//  6. TEXT RENDERING
// =====================================================================
static void* const FONT_10 = GLUT_BITMAP_HELVETICA_10;
static void* const FONT_12 = GLUT_BITMAP_HELVETICA_12;
static void* const FONT_18 = GLUT_BITMAP_HELVETICA_18;

static void drawText(float x, float y, const std::string& s, void* font = FONT_12) {
    glRasterPos2f(x, y);
    for (size_t i = 0; i < s.size(); ++i) glutBitmapCharacter(font, (unsigned char)s[i]);
}
static int textWidth(const std::string& s, void* font = FONT_12) {
    int w = 0;
    for (size_t i = 0; i < s.size(); ++i) w += glutBitmapWidth(font, (unsigned char)s[i]);
    return w;
}
static void drawTextCentered(float cx, float y, const std::string& s, void* font = FONT_12) {
    drawText(cx - textWidth(s, font) * 0.5f, y, s, font);
}
static void drawTextRight(float rx, float y, const std::string& s, void* font = FONT_12) {
    drawText(rx - (float)textWidth(s, font), y, s, font);
}

// stroke (vector) text - scalable, drawn with line segments
static float strokeWidth(const std::string& s, float scale, void* font = GLUT_STROKE_ROMAN) {
    float w = 0.0f;
    for (size_t i = 0; i < s.size(); ++i) w += (float)glutStrokeWidth(font, (unsigned char)s[i]);
    return w * scale;
}
// Many drivers ignore wide lines, so bold text is made by drawing the
// strokes several times with tiny offsets around the original position.
static void drawStroke(float x, float y, const std::string& s, float scale, float lineW,
                       void* font = GLUT_STROKE_ROMAN) {
    float r = std::max(0.0f, (lineW - 1.0f) * 0.5f);  // extra thickness in pixels
    int   n = (int)std::ceil(r / 0.6f);                // offsets at most 0.6 px apart
    float step = n > 0 ? r / n : 0.0f;
    glLineWidth(1.5f);
    for (int i = -n; i <= n; ++i)
        for (int j = -n; j <= n; ++j) {
            float ox = i * step, oy = j * step;
            if (ox * ox + oy * oy > r * r + 0.01f) continue;   // keep a round pen shape
            glPushMatrix();
            glTranslatef(x + ox, y + oy, 0.0f);
            glScalef(scale, scale, 1.0f);
            for (size_t c = 0; c < s.size(); ++c) glutStrokeCharacter(font, (unsigned char)s[c]);
            glPopMatrix();
        }
    glLineWidth(1.0f);
}
static void drawStrokeCentered(float cx, float y, const std::string& s, float scale, float lineW,
                               void* font = GLUT_STROKE_ROMAN) {
    drawStroke(cx - strokeWidth(s, scale, font) * 0.5f, y, s, scale, lineW, font);
}

// =====================================================================
//  7. VEHICLES  (all drawn in local coordinates, then transformed)
// =====================================================================
static void drawSedan(float x, float y, float w, float h, unsigned body,
                      float tiltDeg, bool racingStripes, bool wrecked)
{
    if (wrecked) body = mixColor(body, 0x1F2937, 0.75f);
    const float hw = w * 0.5f, hh = h * 0.5f;

    glPushMatrix();
    glTranslatef(x, y, 0.0f);              // TRANSLATION to world position
    glRotatef(tiltDeg, 0.0f, 0.0f, 1.0f);  // ROTATION (steering lean / spin)

    // soft drop shadow
    setColor(0x000000, 0.28f);
    drawRoundedRect(-hw + 4, -hh - 5, w, h, 12);

    // tyres
    setColor(Pal::TIRE);
    const float ty[2] = { hh * 0.50f, -hh * 0.52f };
    for (int i = 0; i < 2; ++i) {
        drawRoundedRect(-hw - 4, ty[i] - 11, 9, 22, 3);
        drawRoundedRect( hw - 5, ty[i] - 11, 9, 22, 3);
    }

    // body: darker rim + main paint gives a bevelled look
    setColor(shade(body, 0.62f));
    drawRoundedRect(-hw, -hh, w, h, 13);
    setColor(body);
    drawRoundedRect(-hw + 3, -hh + 3, w - 6, h - 6, 11);

    // bonnet highlight
    setColor(0xFFFFFF, 0.10f);
    drawRoundedRect(-hw + 9, hh * 0.45f, w - 18, hh * 0.42f, 6);

    // roof panel
    setColor(shade(body, 1.10f));
    drawRoundedRect(-hw + 8, -hh * 0.34f, w - 16, hh * 0.42f, 6);

    // racing stripes
    if (racingStripes) {
        setColor(0xF8FAFC, wrecked ? 0.35f : 0.92f);
        drawRect(-7.0f, -hh + 4, 4.0f, h - 8);
        drawRect( 3.0f, -hh + 4, 4.0f, h - 8);
    }

    // windscreen (trapezoid)
    setColor(Pal::GLASS);
    glBegin(GL_POLYGON);
        glVertex2f(-hw + 7,  hh * 0.10f);
        glVertex2f( hw - 7,  hh * 0.10f);
        glVertex2f( hw - 11, hh * 0.40f);
        glVertex2f(-hw + 11, hh * 0.40f);
    glEnd();
    setColor(0xFFFFFF, 0.16f);              // glass reflection
    glBegin(GL_TRIANGLES);
        glVertex2f(-hw + 12, hh * 0.13f);
        glVertex2f(-hw + 22, hh * 0.13f);
        glVertex2f(-hw + 14, hh * 0.36f);
    glEnd();

    // rear window
    setColor(Pal::GLASS);
    glBegin(GL_POLYGON);
        glVertex2f(-hw + 10, -hh * 0.60f);
        glVertex2f( hw - 10, -hh * 0.60f);
        glVertex2f( hw - 8,  -hh * 0.38f);
        glVertex2f(-hw + 8,  -hh * 0.38f);
    glEnd();

    // side windows
    setColor(Pal::GLASS, 0.85f);
    drawRect(-hw + 4, -hh * 0.30f, 4, hh * 0.36f);
    drawRect( hw - 8, -hh * 0.30f, 4, hh * 0.36f);

    // head & tail lights
    setColor(wrecked ? 0x475569 : Pal::HEADLIGHT);
    drawRoundedRect(-hw + 5,  hh - 7, 11, 5, 2);
    drawRoundedRect( hw - 16, hh - 7, 11, 5, 2);
    setColor(wrecked ? 0x475569 : Pal::TAILLIGHT);
    drawRoundedRect(-hw + 5,  -hh + 2, 11, 5, 2);
    drawRoundedRect( hw - 16, -hh + 2, 11, 5, 2);

    // side mirrors
    setColor(shade(body, 0.62f));
    drawRoundedRect(-hw - 6, hh * 0.12f, 7, 6, 2);
    drawRoundedRect( hw - 1, hh * 0.12f, 7, 6, 2);

    glPopMatrix();
}

static void drawTruck(float x, float y, float w, float h, unsigned cab, unsigned cargo)
{
    const float hw = w * 0.5f, hh = h * 0.5f, cabLen = 38.0f;
    const float boxTop = hh - cabLen - 6;

    glPushMatrix();
    glTranslatef(x, y, 0.0f);

    setColor(0x000000, 0.28f);
    drawRoundedRect(-hw + 5, -hh - 6, w, h, 8);

    // tyres - three axles
    setColor(Pal::TIRE);
    const float ty[3] = { hh - 22, -hh + 46, -hh + 20 };
    for (int i = 0; i < 3; ++i) {
        drawRoundedRect(-hw - 4, ty[i] - 10, 9, 20, 3);
        drawRoundedRect( hw - 5, ty[i] - 10, 9, 20, 3);
    }

    // cargo container with roof ribs
    setColor(shade(cargo, 0.68f));
    drawRoundedRect(-hw, -hh, w, boxTop + hh, 5);
    setColor(cargo);
    drawRoundedRect(-hw + 3, -hh + 3, w - 6, boxTop + hh - 6, 4);
    setColor(shade(cargo, 0.84f));
    for (float ry = -hh + 12; ry < boxTop - 6; ry += 13) drawRect(-hw + 6, ry, w - 12, 2);
    setColor(cab, 0.85f);                     // company stripe
    drawRect(-3, -hh + 6, 6, boxTop + hh - 12);

    // coupling
    setColor(0x1F2937);
    drawRect(-8, boxTop, 16, 6);

    // cab
    setColor(shade(cab, 0.62f));
    drawRoundedRect(-hw + 2, hh - cabLen, w - 4, cabLen, 9);
    setColor(cab);
    drawRoundedRect(-hw + 5, hh - cabLen + 3, w - 10, cabLen - 6, 7);
    setColor(Pal::GLASS);
    drawRoundedRect(-hw + 8, hh - 17, w - 16, 9, 3);
    setColor(0xFFFFFF, 0.15f);
    drawRect(-hw + 11, hh - 15, 8, 5);

    // lights
    setColor(Pal::HEADLIGHT);
    drawRoundedRect(-hw + 5,  hh - 6, 10, 4, 2);
    drawRoundedRect( hw - 15, hh - 6, 10, 4, 2);
    setColor(Pal::TAILLIGHT);
    drawRoundedRect(-hw + 4,  -hh + 1, 10, 4, 2);
    drawRoundedRect( hw - 14, -hh + 1, 10, 4, 2);

    glPopMatrix();
}

static void drawVehicle(const Vehicle& v) {
    if (v.type == TRUCK) drawTruck(v.x, v.y, v.w, v.h, v.body, v.cargo);
    else                 drawSedan(v.x, v.y, v.w, v.h, v.body, 0.0f, false, false);
}

static bool playerWrecked() {
    return exploded && (state == CRASHING || state == GAME_OVER);
}

static void drawPlayer() {
    drawSedan(player.x, player.y, player.w, player.h, Pal::PLAYER, player.tilt, true, playerWrecked());
}

// =====================================================================
//  8. PICKUPS
// =====================================================================
static void drawCoin(float x, float y, float phase) {
    float sx = fabsf(cosf(phase));               // spinning coin illusion
    if (sx < 0.18f) sx = 0.18f;

    setColor(Pal::COIN, 0.16f);
    drawCircle(x, y, 19);

    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    glScalef(sx, 1.0f, 1.0f);                    // SCALING transformation
    setColor(Pal::COIN_EDGE);  drawCircle(0, 0, 13);
    setColor(Pal::COIN);       drawCircle(0, 0, 10.5f);
    setColor(Pal::COIN_SHINE); drawCircle(-2.5f, 2.5f, 5.0f);
    setColor(Pal::COIN_EDGE);  drawRect(-1.5f, -6.0f, 3.0f, 12.0f);
    glPopMatrix();
}

static void drawFuelCan(float x, float y, float phase) {
    float pulse = 0.5f + 0.5f * sinf(phase * 1.4f);
    drawGlow(x, y, 34, Pal::AMBER, 0.20f + 0.18f * pulse);

    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    float s = 1.0f + 0.06f * pulse;
    glScalef(s, s, 1.0f);

    setColor(0x000000, 0.25f); drawRoundedRect(-8, -18, 22, 28, 4);
    setColor(Pal::FUEL_DARK);  drawRoundedRect(-11, -14, 22, 28, 4);
    setColor(Pal::FUEL);       drawRoundedRect(-9, -12, 18, 24, 3);

    setColor(0xFCA5A5, 0.75f);                   // embossed "X"
    glLineWidth(2.0f);
    glBegin(GL_LINES);
        glVertex2f(-5, -7); glVertex2f(5, 7);
        glVertex2f(5, -7);  glVertex2f(-5, 7);
    glEnd();
    glLineWidth(1.0f);

    setColor(0xFACC15);        drawRect(-10, 14, 6, 5);    // spout
    setColor(Pal::FUEL_DARK);  drawRect(-1, 14, 9, 4);     // handle
    glPopMatrix();
}

static void drawPickups() {
    for (size_t i = 0; i < pickups.size(); ++i) {
        const Pickup& p = pickups[i];
        if (p.type == COIN) drawCoin(p.x, p.y, p.phase);
        else                drawFuelCan(p.x, p.y, p.phase);
    }
}

// =====================================================================
//  9. SCENERY  (grass, road, trees, rocks, street lamps)
// =====================================================================
static void drawTree(float x, float y, float r) {
    setColor(Pal::TREE_DARK);  drawCircle(x, y, r);
    setColor(Pal::TREE_MID);   drawCircle(x - r * 0.12f, y + r * 0.10f, r * 0.78f);
    setColor(Pal::TREE_LIGHT); drawCircle(x - r * 0.30f, y + r * 0.30f, r * 0.38f);
}

static void drawPine(float x, float y, float r, float rot) {
    setColor(Pal::PINE_DARK);                    drawStar(x, y, r,         r * 0.62f, 9, rot);
    setColor(Pal::PINE_LIGHT);                   drawStar(x, y, r * 0.70f, r * 0.42f, 9, rot + 20);
    setColor(shade(Pal::PINE_LIGHT, 1.25f));     drawStar(x, y, r * 0.38f, r * 0.22f, 9, rot + 40);
}

static void drawBush(float x, float y, float r) {
    setColor(Pal::TREE_MID);
    drawCircle(x - r * 0.6f, y, r * 0.75f);
    drawCircle(x + r * 0.6f, y - r * 0.1f, r * 0.7f);
    drawCircle(x, y + r * 0.35f, r * 0.8f);
    setColor(Pal::TREE_LIGHT);
    drawCircle(x - r * 0.2f, y + r * 0.5f, r * 0.35f);
    setColor(0xFDE68A, 0.9f);                    // small flowers
    drawCircle(x - r * 0.7f, y + r * 0.2f, 1.8f);
    drawCircle(x + r * 0.5f, y + r * 0.3f, 1.8f);
    drawCircle(x + r * 0.1f, y - r * 0.3f, 1.8f);
}

static void drawRock(float x, float y, float r, float rot) {
    static const float k[8] = { 1.0f, 0.82f, 0.95f, 0.78f, 1.05f, 0.86f, 0.98f, 0.80f };
    for (int pass = 0; pass < 2; ++pass) {
        float sc = pass == 0 ? 1.0f : 0.72f;
        setColor(pass == 0 ? Pal::ROCK_DARK : Pal::ROCK);
        glBegin(GL_POLYGON);
        for (int i = 0; i < 8; ++i) {
            float t = (rot + i * 45.0f) * PI / 180.0f;
            glVertex2f(x - pass * 1.5f + r * sc * k[i] * cosf(t), y + pass * 1.5f + r * sc * k[i] * sinf(t));
        }
        glEnd();
    }
}

static void drawProp(const Prop& p, bool shadowPass) {
    if (shadowPass) {
        setColor(0x000000, 0.22f);
        drawCircle(p.x + 7, p.y - 7, p.type == BUSH ? p.size * 1.2f : p.size);
        return;
    }
    switch (p.type) {
        case TREE: drawTree(p.x, p.y, p.size);        break;
        case PINE: drawPine(p.x, p.y, p.size, p.rot); break;
        case BUSH: drawBush(p.x, p.y, p.size);        break;
        default:   drawRock(p.x, p.y, p.size, p.rot); break;
    }
}

static void drawProps() {
    for (size_t i = 0; i < props.size(); ++i) drawProp(props[i], true);
    for (size_t i = 0; i < props.size(); ++i) drawProp(props[i], false);
}

static void drawGrass() {
    setColor(Pal::GRASS_A);
    drawRect(0, 0, (float)WIN_W, (float)WIN_H);

    // mowed stripes that scroll with the road
    const float band = 60.0f;
    float off = (float)fmod(roadScroll, band * 2.0);
    setColor(Pal::GRASS_B);
    for (float y = -off; y < WIN_H; y += band * 2.0f) {
        drawRect(0, y, ROAD_LEFT - 24, band);
        drawRect(ROAD_RIGHT + 24, y, WIN_W - ROAD_RIGHT - 24, band);
    }
    // soft shade where grass meets the curb
    glBegin(GL_QUADS);
        setColor(0x000000, 0.0f);  glVertex2f(ROAD_LEFT - 54, 0); glVertex2f(ROAD_LEFT - 54, (float)WIN_H);
        setColor(0x000000, 0.18f); glVertex2f(ROAD_LEFT - 24, (float)WIN_H); glVertex2f(ROAD_LEFT - 24, 0);
        setColor(0x000000, 0.18f); glVertex2f(ROAD_RIGHT + 24, 0); glVertex2f(ROAD_RIGHT + 24, (float)WIN_H);
        setColor(0x000000, 0.0f);  glVertex2f(ROAD_RIGHT + 54, (float)WIN_H); glVertex2f(ROAD_RIGHT + 54, 0);
    glEnd();
}

static void drawRoadMarks() {
    float base = (float)fmod(roadScroll, (double)MARK_PERIOD);
    for (size_t i = 0; i < roadMarks.size(); ++i) {
        const RoadMark& m = roadMarks[i];
        float y = m.y - base;
        if (y < -160.0f) y += MARK_PERIOD;
        if (m.type == 0) {                          // oil stain (ellipse)
            glPushMatrix();
            glTranslatef(m.x, y, 0.0f);
            glScalef(1.0f, 0.65f, 1.0f);
            setColor(0x0F141B, 0.22f);
            drawCircle(0, 0, m.len);
            setColor(0x0F141B, 0.18f);
            drawCircle(m.len * 0.3f, m.len * 0.2f, m.len * 0.55f);
            glPopMatrix();
        } else {                                    // skid marks (two tyre tracks)
            setColor(0x111827, 0.20f);
            drawRect(m.x - 20, y, 6, m.len);
            drawRect(m.x + 14, y, 6, m.len);
        }
    }
}

static void drawRoad() {
    // rumble-strip curbs
    const float seg = 34.0f;
    float off = (float)fmod(roadScroll, seg * 2.0);
    for (float y = -off; y < WIN_H; y += seg * 2.0f) {
        setColor(Pal::CURB_RED);
        drawRect(ROAD_LEFT - 24, y, 12, seg);
        drawRect(ROAD_RIGHT + 12, y, 12, seg);
        setColor(Pal::CURB_WHITE);
        drawRect(ROAD_LEFT - 24, y + seg, 12, seg);
        drawRect(ROAD_RIGHT + 12, y + seg, 12, seg);
    }

    // shoulders
    setColor(Pal::SHOULDER);
    drawRect(ROAD_LEFT - 12, 0, 12, (float)WIN_H);
    drawRect(ROAD_RIGHT, 0, 12, (float)WIN_H);

    // asphalt with a soft horizontal gradient (lighter in the middle)
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= 8; ++i) {
        float t = i / 8.0f;
        float k = 1.0f - 4.0f * (t - 0.5f) * (t - 0.5f);
        setColor(mixColor(Pal::ASPHALT_EDGE, Pal::ASPHALT, k));
        float x = ROAD_LEFT + ROAD_W * t;
        glVertex2f(x, 0.0f);
        glVertex2f(x, (float)WIN_H);
    }
    glEnd();

    drawRoadMarks();

    // solid edge lines
    setColor(Pal::EDGE_LINE, 0.9f);
    drawRect(ROAD_LEFT + 6, 0, 4, (float)WIN_H);
    drawRect(ROAD_RIGHT - 10, 0, 4, (float)WIN_H);

    // dashed lane separators
    const float dash = 46.0f, gap = 46.0f;
    float doff = (float)fmod(roadScroll, (double)(dash + gap));
    setColor(Pal::LANE_MARK, 0.85f);
    for (int l = 1; l < LANES; ++l) {
        float x = ROAD_LEFT + LANE_W * l - 3.0f;
        for (float y = -doff; y < WIN_H; y += dash + gap) drawRect(x, y, 6, dash);
    }
}

static void drawLampPost(float x, float y, int dir) {
    const float arm = 48.0f;
    float headX = x + dir * arm;
    setColor(0x000000, 0.22f);                             // shadow
    drawRect(std::min(x, headX) + 5, y - 7, arm, 4);
    setColor(Pal::LAMP_POLE);
    drawCircle(x, y, 6);
    drawRect(std::min(x, headX), y - 2, arm, 4);
    setColor(Pal::PANEL_LINE);
    drawRoundedRect(headX - 9, y - 5, 18, 10, 3);
    setColor(Pal::LAMP_LIGHT, nightMode ? 1.0f : 0.75f);
    drawRoundedRect(headX - 6, y - 3, 12, 6, 2);
}

static void drawLamps(bool glowOnly) {
    float off = (float)fmod(roadScroll, (double)LAMP_GAP);
    for (float y = -off - LAMP_GAP; y < WIN_H + LAMP_GAP; y += LAMP_GAP) {
        float yl = y, yr = y + LAMP_GAP * 0.5f;
        if (glowOnly) {
            drawGlow(ROAD_LEFT - 36 + 48,  yl, 120, Pal::LAMP_LIGHT, 0.30f);
            drawGlow(ROAD_RIGHT + 36 - 48, yr, 120, Pal::LAMP_LIGHT, 0.30f);
            drawGlow(ROAD_LEFT - 36 + 48,  yl, 18,  Pal::LAMP_LIGHT, 0.85f);
            drawGlow(ROAD_RIGHT + 36 - 48, yr, 18,  Pal::LAMP_LIGHT, 0.85f);
        } else {
            drawLampPost(ROAD_LEFT - 36,  yl, +1);
            drawLampPost(ROAD_RIGHT + 36, yr, -1);
        }
    }
}

// streaks that appear on the road at very high speed
static void drawSpeedStreaks() {
    if (state != PLAYING) return;
    float k = (speed - cruiseSpeed * 1.15f) / (cruiseSpeed * 0.40f);
    if (k <= 0.0f) return;
    k = std::min(k, 1.0f);
    for (int i = 0; i < 12; ++i) {
        float x = ROAD_LEFT + 16 + fmodf(i * 97.31f, ROAD_W - 32);
        float y = (float)fmod(i * 211.7 - roadScroll * 1.6, WIN_H + 200.0);
        if (y < 0) y += WIN_H + 200.0f;
        setColor(0xFFFFFF, 0.08f + 0.10f * k);
        drawRect(x, y - 100.0f, 2.0f, 60.0f + 90.0f * k);
    }
}

// =====================================================================
//  10. PARTICLE SYSTEM
// =====================================================================
static void addParticle(float x, float y, float vx, float vy, float life, float size,
                        float grow, float alpha, unsigned color, bool additive) {
    Particle p = { x, y, vx, vy, life, life, size, grow, alpha, color, additive };
    particles.push_back(p);
}

static void spawnExplosion(float x, float y) {
    static const unsigned fire[4]  = { 0xFDE68A, 0xFBBF24, 0xF97316, 0xEF4444 };
    static const unsigned smoke[3] = { 0x334155, 0x475569, 0x64748B };
    for (int i = 0; i < 50; ++i) {
        float a = frand(0, 2 * PI), v = frand(80, 330);
        addParticle(x, y, cosf(a) * v, sinf(a) * v, frand(0.45f, 1.0f), frand(5, 13), 10,
                    0.95f, fire[std::rand() % 4], true);
    }
    for (int i = 0; i < 28; ++i) {
        float a = frand(0, 2 * PI), v = frand(20, 90);
        addParticle(x, y, cosf(a) * v, sinf(a) * v, frand(1.2f, 2.2f), frand(10, 18), 24,
                    0.55f, smoke[std::rand() % 3], false);
    }
    for (int i = 0; i < 18; ++i) {
        float a = frand(0, 2 * PI), v = frand(260, 480);
        addParticle(x, y, cosf(a) * v, sinf(a) * v, frand(0.25f, 0.5f), frand(2, 3), 0,
                    1.0f, 0xFFFFFF, true);
    }
}

static void spawnSparkle(float x, float y, unsigned color) {
    for (int i = 0; i < 14; ++i) {
        float a = frand(0, 2 * PI), v = frand(60, 180);
        addParticle(x, y, cosf(a) * v, sinf(a) * v, frand(0.3f, 0.6f), frand(2, 4), 0,
                    1.0f, color, true);
    }
}

static void updateParticles(float dt) {
    float damp = 1.0f / (1.0f + 2.2f * dt);
    for (size_t i = 0; i < particles.size(); ++i) {
        Particle& p = particles[i];
        p.x += p.vx * dt;
        p.y += p.vy * dt;
        p.vx *= damp;
        p.vy *= damp;
        p.size += p.grow * dt;
        p.life -= dt;
    }
    particles.erase(std::remove_if(particles.begin(), particles.end(),
                    [](const Particle& p) { return p.life <= 0.0f; }), particles.end());
}

static void drawParticles(bool additivePass) {
    if (additivePass) glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    for (size_t i = 0; i < particles.size(); ++i) {
        const Particle& p = particles[i];
        if (p.additive != additivePass) continue;
        setColor(p.color, p.alpha * (p.life / p.maxLife));
        drawCircle(p.x, p.y, p.size, 16);
    }
    if (additivePass) glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

// =====================================================================
//  11. NIGHT MODE LIGHTING  (dark overlay + additive light sources)
// =====================================================================
static void drawCarLights(float x, float y, float w, float h, float tilt) {
    const float hw = w * 0.5f, hh = h * 0.5f, len = 240.0f;
    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    glRotatef(tilt, 0.0f, 0.0f, 1.0f);
    glBegin(GL_QUADS);                         // headlight beam (gradient trapezoid)
        setColor(Pal::HEADLIGHT, 0.34f);
        glVertex2f(-hw + 4, hh - 4);
        glVertex2f( hw - 4, hh - 4);
        setColor(Pal::HEADLIGHT, 0.0f);
        glVertex2f( hw + 38, hh + len);
        glVertex2f(-hw - 38, hh + len);
    glEnd();
    drawGlow(-hw + 10, hh - 4, 16, Pal::HEADLIGHT, 0.90f);
    drawGlow( hw - 10, hh - 4, 16, Pal::HEADLIGHT, 0.90f);
    drawGlow(-hw + 10, -hh + 4, 20, Pal::TAILLIGHT, 0.75f);
    drawGlow( hw - 10, -hh + 4, 20, Pal::TAILLIGHT, 0.75f);
    glPopMatrix();
}

static void drawNightLighting() {
    setColor(Pal::NIGHT, 0.66f);
    drawRect(0, 0, (float)WIN_W, (float)WIN_H);

    glBlendFunc(GL_SRC_ALPHA, GL_ONE);         // additive blending = light
    drawLamps(true);
    for (size_t i = 0; i < traffic.size(); ++i)
        drawCarLights(traffic[i].x, traffic[i].y, traffic[i].w, traffic[i].h, 0.0f);
    if (state != MENU && !playerWrecked())
        drawCarLights(player.x, player.y, player.w, player.h, player.tilt);
    for (size_t i = 0; i < pickups.size(); ++i)
        drawGlow(pickups[i].x, pickups[i].y, 28,
                 pickups[i].type == COIN ? Pal::COIN : Pal::AMBER, 0.35f);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

// =====================================================================
//  12. HUD  (score card, speedometer, fuel gauge)
// =====================================================================
static void drawPanel(float x, float y, float w, float h, float alpha = 0.90f) {
    setColor(0x000000, 0.30f);
    drawRoundedRect(x + 3, y - 4, w, h, 14);
    setColor(Pal::PANEL, alpha);
    drawRoundedRect(x, y, w, h, 14);
    setColor(Pal::PANEL_LINE, 0.9f);
    drawRoundedRectOutline(x, y, w, h, 14, 1.2f);
    setColor(Pal::ACCENT);
    drawRect(x + 18, y + h - 3, 46, 3);                    // accent tab
}

static float drawKeyCap(float x, float y, const std::string& label) {
    float w = textWidth(label, FONT_10) + 14.0f;
    setColor(Pal::PANEL_LIGHT);
    drawRoundedRect(x, y - 6, w, 20, 4);
    setColor(Pal::PANEL_LINE);
    drawRoundedRectOutline(x, y - 6, w, 20, 4);
    setColor(Pal::TEXT);
    drawText(x + 7, y + 1, label, FONT_10);
    return w;
}

// draws a row of "[KEY] description" hints centred on cx
static void drawHintRow(float cx, float y, const char* const* keys, const char* const* texts, int n) {
    float total = 0.0f;
    for (int i = 0; i < n; ++i)
        total += textWidth(keys[i], FONT_10) + 14.0f + 8.0f + textWidth(texts[i], FONT_12) + (i < n - 1 ? 26.0f : 0.0f);
    float x = cx - total * 0.5f;
    for (int i = 0; i < n; ++i) {
        x += drawKeyCap(x, y, keys[i]) + 8.0f;
        setColor(Pal::TEXT_MUTED);
        drawText(x, y + 1, texts[i], FONT_12);
        x += textWidth(texts[i], FONT_12) + 26.0f;
    }
}

static void drawStatRow(float x, float y, float w, const std::string& label,
                        const std::string& value, unsigned valueColor, bool separator) {
    setColor(Pal::TEXT_MUTED);
    drawText(x, y, label, FONT_12);
    setColor(valueColor);
    drawTextRight(x + w, y, value, FONT_12);
    if (separator) {
        setColor(Pal::PANEL_LINE, 0.6f);
        drawRect(x, y - 11, w, 1);
    }
}

static void drawSpeedometer(float cx, float cy, float r, float kmh) {
    const float A0 = 215.0f, A1 = -35.0f;            // sweep of 250 degrees
    float t = clampf(kmh / GAUGE_MAX_KMH, 0.0f, 1.0f);
    float aVal = A0 + (A1 - A0) * t;

    setColor(Pal::PANEL_LINE);
    drawArc(cx, cy, r, 8, A1, A0);
    setColor(t < 0.6f ? Pal::ACCENT : (t < 0.85f ? Pal::AMBER : Pal::DANGER));
    drawArc(cx, cy, r, 8, aVal, A0);

    glLineWidth(1.5f);
    glBegin(GL_LINES);
    for (int i = 0; i <= 16; ++i) {
        float a = (A0 + (A1 - A0) * i / 16.0f) * PI / 180.0f;
        bool major = (i % 4 == 0);
        float r0 = r - 9, r1 = major ? r - 19 : r - 14;
        setColor(major ? Pal::TEXT : Pal::TEXT_MUTED, major ? 0.9f : 0.55f);
        glVertex2f(cx + r0 * cosf(a), cy + r0 * sinf(a));
        glVertex2f(cx + r1 * cosf(a), cy + r1 * sinf(a));
    }
    glEnd();
    glLineWidth(1.0f);

    setColor(Pal::TEXT_MUTED);
    for (int i = 0; i <= 4; ++i) {
        float a = (A0 + (A1 - A0) * i / 4.0f) * PI / 180.0f;
        std::string s = std::to_string(i * 80);
        drawTextCentered(cx + (r - 31) * cosf(a), cy + (r - 31) * sinf(a) - 4, s, FONT_10);
    }

    // needle: drawn pointing up, then rotated to the current value
    glPushMatrix();
    glTranslatef(cx, cy, 0.0f);
    glRotatef(aVal - 90.0f, 0.0f, 0.0f, 1.0f);
    setColor(Pal::DANGER);
    glBegin(GL_TRIANGLES);
        glVertex2f(-3.5f, 0.0f);
        glVertex2f( 3.5f, 0.0f);
        glVertex2f( 0.0f, r - 13);
    glEnd();
    glPopMatrix();
    setColor(Pal::PANEL_LIGHT); drawCircle(cx, cy, 8);
    setColor(Pal::DANGER);      drawCircle(cx, cy, 3.5f);

    char buf[16];
    std::snprintf(buf, sizeof buf, "%03d", (int)kmh);
    setColor(Pal::TEXT);
    drawStrokeCentered(cx, cy - 55, buf, 0.20f, 2.0f, GLUT_STROKE_MONO_ROMAN);
    setColor(Pal::TEXT_MUTED);
    drawTextCentered(cx, cy - 71, "KM/H", FONT_10);
}

static void drawHUD() {
    char buf[64];

    // ---------------- left card : score & statistics ----------------
    const float lx = 20, ly = 420, lw = 260, lh = 260;
    drawPanel(lx, ly, lw, lh);
    setColor(Pal::TEXT_MUTED);
    drawText(lx + 20, ly + lh - 28, "SCORE", FONT_12);

    std::snprintf(buf, sizeof buf, "%06d", (int)score);
    setColor(Pal::TEXT);
    drawStroke(lx + 20, ly + lh - 72, buf, 0.30f, 2.4f, GLUT_STROKE_MONO_ROMAN);

    float prog = level >= MAX_LEVEL ? 1.0f
               : clampf((score - (level - 1) * POINTS_PER_LEVEL) / POINTS_PER_LEVEL, 0.0f, 1.0f);
    setColor(Pal::TEXT_MUTED);
    drawText(lx + 20, ly + lh - 96, "NEXT LEVEL", FONT_10);
    std::snprintf(buf, sizeof buf, "%d%%", (int)(prog * 100));
    drawTextRight(lx + lw - 20, ly + lh - 96, buf, FONT_10);
    setColor(Pal::PANEL_LINE);
    drawRoundedRect(lx + 20, ly + lh - 112, lw - 40, 6, 3);
    setColor(Pal::ACCENT);
    drawRoundedRect(lx + 20, ly + lh - 112, (lw - 40) * prog, 6, 3);

    std::snprintf(buf, sizeof buf, "%d / %d", level, MAX_LEVEL);
    drawStatRow(lx + 20, ly + 115, lw - 40, "LEVEL", buf, Pal::ACCENT, true);
    std::snprintf(buf, sizeof buf, "%d", std::max(highScore, (int)score));
    drawStatRow(lx + 20, ly + 85, lw - 40, "BEST", buf, Pal::AMBER, true);
    std::snprintf(buf, sizeof buf, "%d", coins);
    drawStatRow(lx + 20, ly + 55, lw - 40, "COINS", buf, Pal::COIN, true);
    std::snprintf(buf, sizeof buf, "%.2f km", distanceTravelled * 0.0694f / 1000.0f);
    drawStatRow(lx + 20, ly + 25, lw - 40, "DISTANCE", buf, Pal::TEXT, false);

    // ---------------- right card : speedometer & fuel ----------------
    const float rx = 720, ry = 420, rw = 260, rh = 260;
    drawPanel(rx, ry, rw, rh);
    setColor(Pal::TEXT_MUTED);
    drawText(rx + 20, ry + rh - 28, "SPEED", FONT_12);

    const char* mode = nightMode ? "NIGHT" : "DAY";
    float pw = textWidth(mode, FONT_10) + 16.0f;
    setColor(nightMode ? 0x312E81 : 0x134E4A);
    drawRoundedRect(rx + rw - 20 - pw, ry + rh - 34, pw, 18, 9);
    setColor(nightMode ? 0xC7D2FE : Pal::ACCENT);
    drawText(rx + rw - 20 - pw + 8, ry + rh - 28, mode, FONT_10);

    drawSpeedometer(rx + rw * 0.5f, ry + 140, 72, speed * 0.25f);

    unsigned fuelColor = fuel > 50 ? Pal::SUCCESS : (fuel > 25 ? Pal::AMBER : Pal::DANGER);
    setColor(Pal::TEXT_MUTED);
    drawText(rx + 20, ry + 46, "FUEL", FONT_12);
    std::snprintf(buf, sizeof buf, "%d%%", (int)std::ceil(fuel));
    setColor(fuelColor);
    drawTextRight(rx + rw - 20, ry + 46, buf, FONT_12);
    setColor(Pal::PANEL_LINE);
    drawRoundedRect(rx + 20, ry + 24, rw - 40, 10, 5);
    setColor(fuelColor);
    drawRoundedRect(rx + 20, ry + 24, (rw - 40) * clampf(fuel / 100.0f, 0.0f, 1.0f), 10, 5);
    if (fuel < 25 && state == PLAYING && fmodf(globalTime, 0.6f) < 0.3f) {
        setColor(Pal::DANGER);
        drawRoundedRectOutline(rx + 17, ry + 21, rw - 34, 16, 8, 1.5f);
    }

    // ---------------- bottom-left : controls hint ----------------
    setColor(Pal::PANEL, 0.80f);
    drawRoundedRect(20, 20, 260, 58, 10);
    setColor(Pal::TEXT_MUTED);
    drawText(34, 56, "ARROWS / WASD   drive & steer", FONT_10);
    drawText(34, 36, "P pause   N night   F fullscreen", FONT_10);

    // ---------------- banners ----------------
    if (levelBanner > 0.0f) {
        float a = std::min(1.0f, levelBanner * 2.5f) * std::min(1.0f, (2.4f - levelBanner) * 5.0f);
        setColor(Pal::PANEL, 0.92f * a);
        drawRoundedRect(WIN_W * 0.5f - 120, 596, 240, 70, 14);
        setColor(Pal::ACCENT, a);
        drawRect(WIN_W * 0.5f - 120 + 18, 596 + 67, 46, 3);
        std::snprintf(buf, sizeof buf, "LEVEL %d", level);
        setColor(Pal::TEXT, a);
        drawStrokeCentered(WIN_W * 0.5f, 628, buf, 0.24f, 2.6f);
        setColor(Pal::ACCENT, a);
        drawTextCentered(WIN_W * 0.5f, 608, "Traffic is speeding up", FONT_12);
    } else if (state == PLAYING && fuel < 20 && fmodf(globalTime, 0.8f) < 0.5f) {
        setColor(Pal::DANGER, 0.92f);
        drawRoundedRect(WIN_W * 0.5f - 80, 636, 160, 32, 16);
        setColor(0xFFFFFF);
        drawTextCentered(WIN_W * 0.5f, 647, "LOW FUEL", FONT_12);
    }
}

// =====================================================================
//  13. SCREEN OVERLAYS  (menu, countdown, pause, game over)
// =====================================================================
static void dimScreen(float a) {
    setColor(Pal::BG, a);
    drawRect(0, 0, (float)WIN_W, (float)WIN_H);
}

static void drawMenu() {
    dimScreen(0.55f);
    const float cx = WIN_W * 0.5f;
    const float x = cx - 255, y = 96, w = 510, h = 530, top = y + h;
    drawPanel(x, y, w, h, 0.95f);

    // two-tone title
    const std::string t1 = "HIGHWAY ", t2 = "RUSH";
    const float ts = 0.36f;
    float tx = cx - strokeWidth(t1 + t2, ts) * 0.5f;
    setColor(Pal::TEXT);
    drawStroke(tx, top - 72, t1, ts, 3.2f);
    setColor(Pal::ACCENT);
    drawStroke(tx + strokeWidth(t1, ts), top - 72, t2, ts, 3.2f);
    setColor(Pal::TEXT_MUTED);
    drawTextCentered(cx, top - 100, "2D CAR RACING GAME   |   OpenGL  &  C++", FONT_12);

    setColor(Pal::PANEL_LINE);
    drawRect(cx - 210, top - 118, 420, 1);

    // animated hero car with speed lines (translate + scale + rotate)
    float bob = sinf(globalTime * 6.0f) * 1.5f;
    for (int i = 0; i < 5; ++i) {
        float len = 40.0f + 25.0f * ((i * 37) % 3);
        float lx = cx - 95 - len - fmodf(globalTime * 220.0f + i * 41.0f, 60.0f);
        setColor(Pal::ACCENT, 0.25f + 0.12f * (i % 3));
        drawRoundedRect(lx, top - 172 + (i - 2) * 9.0f, len, 3, 1.5f);
    }
    glPushMatrix();
    glTranslatef(cx, top - 172 + bob, 0.0f);
    glScalef(1.05f, 1.05f, 1.0f);
    drawSedan(0, 0, 52, 94, Pal::PLAYER, -90.0f, true, false);
    glPopMatrix();

    // controls
    setColor(Pal::TEXT_MUTED);
    drawTextCentered(cx, top - 232, "C O N T R O L S", FONT_10);
    const char* k1[4][2] = { {"UP", "W"}, {"DOWN", "S"}, {"LEFT", "A"}, {"RIGHT", "D"} };
    const char* d1[4]    = { "Accelerate", "Brake", "Steer left", "Steer right" };
    const char* k2[4]    = { "P", "N", "F", "ESC" };
    const char* d2[4]    = { "Pause / resume", "Day / night mode", "Fullscreen", "Quit game" };
    for (int i = 0; i < 4; ++i) {
        float ry = top - 262 - i * 28.0f;
        float kx = cx - 205;
        kx += drawKeyCap(kx, ry, k1[i][0]) + 4;
        drawKeyCap(kx, ry, k1[i][1]);
        setColor(Pal::TEXT);
        drawText(cx - 100, ry + 1, d1[i], FONT_12);
        drawKeyCap(cx + 30, ry, k2[i]);
        setColor(Pal::TEXT);
        drawText(cx + 80, ry + 1, d2[i], FONT_12);
    }

    setColor(Pal::PANEL_LINE);
    drawRect(cx - 210, top - 368, 420, 1);
    setColor(Pal::TEXT_MUTED);
    drawTextCentered(cx, top - 390, "Dodge traffic, collect coins and fuel. Every level gets faster.", FONT_12);

    // pulsing start button
    float pulse = 0.5f + 0.5f * sinf(globalTime * 4.0f);
    setColor(Pal::ACCENT, 0.15f + 0.20f * pulse);
    drawRoundedRect(cx - 138, top - 452 - 4, 276, 52, 26);
    setColor(Pal::ACCENT);
    drawRoundedRect(cx - 130, top - 452, 260, 44, 22);
    setColor(Pal::PANEL);
    drawTextCentered(cx, top - 436, "PRESS ENTER TO START", FONT_18);

    char buf[64];
    std::snprintf(buf, sizeof buf, "BEST SCORE   %d", highScore);
    setColor(Pal::AMBER);
    drawTextCentered(cx, top - 478, buf, FONT_12);
    setColor(Pal::TEXT_MUTED);
    std::string credit = std::string("Developed by ") + DEVELOPER_NAME + "   |   " + STUDENT_ID
                       + "   |   " + SECTION;
    drawTextCentered(cx, top - 506, credit, FONT_10);
}

static void drawCountdown() {
    const float cx = WIN_W * 0.5f, cy = 360.0f;
    int n = (int)std::ceil(countdown);
    float frac = countdown - std::floor(countdown);           // 1 -> 0 within each second
    float s = 0.85f + 0.45f * frac * frac;
    float a = clampf(frac * 3.0f, 0.0f, 1.0f);

    setColor(Pal::PANEL, 0.85f);
    drawCircle(cx, cy, 78, 48);
    setColor(Pal::PANEL_LINE);
    drawArc(cx, cy, 78, 3, 0, 360, 72);
    setColor(Pal::ACCENT);
    drawArc(cx, cy, 78, 5, 90.0f - 360.0f * frac, 90.0f, 72);   // progress ring

    glPushMatrix();
    glTranslatef(cx, cy, 0.0f);
    glScalef(s, s, 1.0f);
    setColor(Pal::TEXT, a);
    drawStrokeCentered(0, -30, std::to_string(n), 0.6f, 4.0f);
    glPopMatrix();

    setColor(Pal::TEXT_MUTED);
    drawTextCentered(cx, cy - 106, "GET READY", FONT_12);
}

static void drawGo() {
    float a = clampf(goTimer / 0.4f, 0.0f, 1.0f);
    float s = 1.0f + (0.9f - goTimer) * 0.6f;
    glPushMatrix();
    glTranslatef(WIN_W * 0.5f, 360.0f, 0.0f);
    glScalef(s, s, 1.0f);
    setColor(Pal::ACCENT, a);
    drawStrokeCentered(0, -30, "GO!", 0.6f, 5.0f);
    glPopMatrix();
}

static void drawPause() {
    dimScreen(0.55f);
    const float cx = WIN_W * 0.5f;
    drawPanel(cx - 200, 270, 400, 170, 0.96f);
    setColor(Pal::TEXT);
    drawStrokeCentered(cx, 375, "PAUSED", 0.30f, 3.0f);
    setColor(Pal::TEXT_MUTED);
    drawTextCentered(cx, 345, "Take a breather. The road will wait.", FONT_12);
    const char* keys[3]  = { "P", "R", "M" };
    const char* texts[3] = { "Resume", "Restart", "Menu" };
    drawHintRow(cx, 300, keys, texts, 3);
}

static void drawGameOver() {
    dimScreen(0.60f);
    const float cx = WIN_W * 0.5f;
    const float w = 440, h = 390, x = cx - w * 0.5f, y = 150, top = y + h;
    drawPanel(x, y, w, h, 0.96f);
    char buf[64];

    setColor(Pal::DANGER);
    drawStrokeCentered(cx, top - 70, "GAME OVER", 0.34f, 3.2f);
    setColor(Pal::TEXT_MUTED);
    drawTextCentered(cx, top - 98, gameOverReason, FONT_12);

    drawTextCentered(cx, top - 136, "FINAL SCORE", FONT_10);
    std::snprintf(buf, sizeof buf, "%d", (int)score);
    setColor(Pal::TEXT);
    drawStrokeCentered(cx, top - 186, buf, 0.42f, 3.2f, GLUT_STROKE_MONO_ROMAN);

    if (newRecord) {
        float pulse = 0.5f + 0.5f * sinf(globalTime * 5.0f);
        setColor(Pal::AMBER, 0.85f + 0.15f * pulse);
        drawRoundedRect(cx - 80, top - 228, 160, 26, 13);
        setColor(Pal::PANEL);
        drawTextCentered(cx, top - 219, "NEW HIGH SCORE!", FONT_12);
    } else {
        std::snprintf(buf, sizeof buf, "BEST   %d", highScore);
        setColor(Pal::AMBER);
        drawTextCentered(cx, top - 219, buf, FONT_12);
    }

    // three statistic columns
    const float sy = top - 280;
    std::string vals[3], labels[3] = { "DISTANCE", "COINS", "LEVEL" };
    std::snprintf(buf, sizeof buf, "%.2f km", distanceTravelled * 0.0694f / 1000.0f); vals[0] = buf;
    vals[1] = std::to_string(coins);
    vals[2] = std::to_string(level);
    for (int i = 0; i < 3; ++i) {
        float colX = cx + (i - 1) * 135.0f;
        setColor(Pal::TEXT_MUTED);
        drawTextCentered(colX, sy + 24, labels[i], FONT_10);
        setColor(i == 1 ? Pal::COIN : Pal::TEXT);
        drawTextCentered(colX, sy, vals[i], FONT_18);
        if (i > 0) {
            setColor(Pal::PANEL_LINE);
            drawRect(colX - 67.5f, sy - 6, 1, 40);
        }
    }

    setColor(Pal::PANEL_LINE);
    drawRect(cx - 190, y + 72, 380, 1);
    const char* keys[3]  = { "R", "M", "ESC" };
    const char* texts[3] = { "Race again", "Main menu", "Quit" };
    drawHintRow(cx, y + 36, keys, texts, 3);
}

// =====================================================================
//  14. GAME LOGIC
// =====================================================================
static float cruiseForLevel(int lv) { return 420.0f + 45.0f * (std::min(lv, MAX_LEVEL) - 1); }
static float maxSpeed() { return cruiseSpeed * 1.55f; }
static float minSpeed() { return cruiseSpeed * 0.55f; }

static void loadHighScore() {
    std::ifstream in(SCORE_FILE);
    if (!(in >> highScore)) highScore = 0;
}
static void saveHighScore() {
    std::ofstream out(SCORE_FILE);
    if (out) out << highScore;
}

static Prop makeProp(bool leftSide, float y) {
    Prop p;
    int r = std::rand() % 100;
    p.type = r < 42 ? TREE : (r < 68 ? PINE : (r < 88 ? BUSH : ROCK));
    switch (p.type) {
        case TREE: p.size = frand(20, 30); break;
        case PINE: p.size = frand(18, 26); break;
        case BUSH: p.size = frand(10, 15); break;
        default:   p.size = frand(7, 11);  break;
    }
    p.x = leftSide ? frand(p.size + 10, ROAD_LEFT - 64 - p.size)
                   : frand(ROAD_RIGHT + 64 + p.size, WIN_W - 10 - p.size);
    p.y = y;
    p.rot = frand(0, 360);
    return p;
}

static void initScenery() {
    props.clear();
    const int perSide = 11;
    const float span = WIN_H + 120.0f;
    for (int side = 0; side < 2; ++side)
        for (int i = 0; i < perSide; ++i)
            props.push_back(makeProp(side == 0, i * span / perSide + frand(-18, 18)));

    roadMarks.clear();
    for (int i = 0; i < 10; ++i) {
        RoadMark m;
        m.type = std::rand() % 2;
        m.x = frand(ROAD_LEFT + 34, ROAD_RIGHT - 34);
        m.y = frand(0, MARK_PERIOD);
        m.len = m.type == 0 ? frand(10, 20) : frand(60, 150);
        roadMarks.push_back(m);
    }
}

// move everything that is fixed to the ground by 'dy' pixels
static void scrollWorld(float dy) {
    roadScroll += dy;
    for (size_t i = 0; i < props.size(); ++i) {
        props[i].y -= dy;
        if (props[i].y < -60.0f)
            props[i] = makeProp(props[i].x < WIN_W * 0.5f, props[i].y + WIN_H + 120.0f);
    }
    for (size_t i = 0; i < pickups.size(); ++i) pickups[i].y -= dy;
    pickups.erase(std::remove_if(pickups.begin(), pickups.end(),
                  [](const Pickup& p) { return p.y < -40.0f; }), pickups.end());
}

static void moveTraffic(float dt) {
    for (size_t i = 0; i < traffic.size(); ++i)
        traffic[i].y -= (speed - trafficSpeed) * dt;           // relative motion
    traffic.erase(std::remove_if(traffic.begin(), traffic.end(),
                  [](const Vehicle& v) { return v.y < -200.0f || v.y > WIN_H + 320.0f; }), traffic.end());
}

// spawns a car at the top while always leaving at least one lane open
static bool trySpawnTraffic() {
    bool blocked[LANES] = { false, false, false };
    for (size_t i = 0; i < traffic.size(); ++i)
        if (traffic[i].y + traffic[i].h * 0.5f > WIN_H - 230.0f) blocked[laneOf(traffic[i].x)] = true;

    int freeLanes[LANES], n = 0;
    for (int l = 0; l < LANES; ++l) if (!blocked[l]) freeLanes[n++] = l;
    if (n <= 1) return false;

    Vehicle v;
    v.type  = (std::rand() % 100 < 14 + level * 2) ? TRUCK : SEDAN;
    v.w     = v.type == TRUCK ? 58.0f : 52.0f;
    v.h     = v.type == TRUCK ? 150.0f : 94.0f;
    v.body  = Pal::TRAFFIC[std::rand() % 6];
    v.cargo = Pal::CARGO[std::rand() % 3];
    v.x     = laneCenter(freeLanes[std::rand() % n]);
    v.y     = WIN_H + v.h * 0.5f + 10.0f;
    traffic.push_back(v);
    return true;
}

// pickups only appear in a lane that has no traffic on screen
static int findClearLane() {
    int order[LANES] = { 0, 1, 2 };
    for (int i = LANES - 1; i > 0; --i) std::swap(order[i], order[std::rand() % (i + 1)]);
    for (int k = 0; k < LANES; ++k) {
        bool clear = true;
        for (size_t i = 0; i < traffic.size(); ++i)
            if (laneOf(traffic[i].x) == order[k] && traffic[i].y < WIN_H + 260.0f) { clear = false; break; }
        if (clear) return order[k];
    }
    return -1;
}

static bool spawnCoinRow() {
    int lane = findClearLane();
    if (lane < 0) return false;
    for (int i = 0; i < 4; ++i) {
        Pickup p = { laneCenter(lane), WIN_H + 30.0f + i * 58.0f, i * 0.6f, COIN };
        pickups.push_back(p);
    }
    return true;
}

static bool spawnFuelCan() {
    int lane = findClearLane();
    if (lane < 0) return false;
    Pickup p = { laneCenter(lane), WIN_H + 40.0f, 0.0f, FUEL_CAN };
    pickups.push_back(p);
    return true;
}

static void emitExhaust(float vy) {
    float side = (std::rand() % 2) ? 12.0f : -12.0f;
    addParticle(player.x + side, player.y - player.h * 0.5f - 2.0f, frand(-15, 15), vy,
                0.5f, 3.0f, 18.0f, 0.35f, 0x94A3B8, false);
}

static void resetGame() {
    traffic.clear();
    pickups.clear();
    particles.clear();
    player.x = laneCenter(1);
    player.y = 120.0f;
    player.tilt = 0.0f;
    level = 1;
    cruiseSpeed  = cruiseForLevel(level);
    trafficSpeed = cruiseSpeed * 0.42f;
    speed = 0.0f;
    fuel = 100.0f;
    score = 0.0f;
    coins = 0;
    distanceTravelled = 0.0f;
    trafficAccum = coinAccum = fuelAccum = 0.0f;
    levelBanner = goTimer = shakeTime = 0.0f;
    exploded = false;
    newRecord = false;
    countdown = 3.0f;
    state = COUNTDOWN;
}

static void goToMenu() {
    traffic.clear();
    pickups.clear();
    particles.clear();
    state = MENU;
}

static void endRun(const std::string& reason, bool explosion) {
    gameOverReason = reason;
    exploded = explosion;
    state = CRASHING;
    stateTimer = explosion ? 1.6f : 1.4f;
    if (explosion) {
        spawnExplosion(player.x, player.y + player.h * 0.25f);
        shakeTime = 0.6f;
        crashSpin = frand(0, 1) < 0.5f ? -frand(220, 320) : frand(220, 320);
    }
}

static void finishRun() {
    state = GAME_OVER;
    if ((int)score > highScore) {
        highScore = (int)score;
        newRecord = true;
        saveHighScore();
    }
}

static void updatePlaying(float dt) {
    // --- steering & tilt ---
    float steer = (holdRight ? 1.0f : 0.0f) - (holdLeft ? 1.0f : 0.0f);
    player.x += steer * (400.0f + level * 12.0f) * dt;
    player.x = clampf(player.x, ROAD_LEFT + player.w * 0.5f + 12.0f, ROAD_RIGHT - player.w * 0.5f - 12.0f);
    player.tilt += (-steer * 9.0f - player.tilt) * std::min(1.0f, dt * 10.0f);

    // --- throttle / brake ---
    if (holdUp)        speed += 340.0f * dt;
    else if (holdDown) speed -= 560.0f * dt;
    else if (speed < cruiseSpeed) speed = std::min(cruiseSpeed, speed + 220.0f * dt);
    else                          speed = std::max(cruiseSpeed, speed - 220.0f * dt);
    speed = clampf(speed, minSpeed(), maxSpeed());

    // --- distance, score, fuel ---
    float travelled = speed * dt;
    distanceTravelled += travelled;
    score += travelled * 0.02f;
    fuel  -= travelled * 0.0065f;

    scrollWorld(travelled);
    moveTraffic(dt);

    // --- spawning ---
    trafficAccum += (speed - trafficSpeed) * dt;
    float gap = std::max(175.0f, 310.0f - (level - 1) * 15.0f);
    if (trafficAccum >= gap && trySpawnTraffic()) trafficAccum = 0.0f;

    coinAccum += travelled;
    if (coinAccum > 1100.0f && spawnCoinRow()) coinAccum = frand(-250, 0);
    fuelAccum += travelled;
    if (fuelAccum > 3600.0f && spawnFuelCan()) fuelAccum = frand(-500, 0);

    for (size_t i = 0; i < pickups.size(); ++i) pickups[i].phase += dt * 5.0f;

    // --- exhaust smoke ---
    exhaustTimer -= dt;
    if (exhaustTimer <= 0.0f) {
        emitExhaust(-speed * 0.8f);
        exhaustTimer = holdUp ? 0.03f : 0.09f;
    }

    // --- pickup collection (AABB) ---
    for (size_t i = 0; i < pickups.size(); ) {
        const Pickup& p = pickups[i];
        if (fabsf(p.x - player.x) < player.w * 0.5f + 12.0f && fabsf(p.y - player.y) < player.h * 0.5f + 12.0f) {
            if (p.type == COIN) { coins++; score += 25.0f; spawnSparkle(p.x, p.y, Pal::COIN); }
            else                { fuel = std::min(100.0f, fuel + 30.0f); spawnSparkle(p.x, p.y, Pal::SUCCESS); }
            pickups.erase(pickups.begin() + i);
        } else {
            ++i;
        }
    }

    // --- traffic collision (AABB with a small forgiving margin) ---
    for (size_t i = 0; i < traffic.size(); ++i) {
        const Vehicle& v = traffic[i];
        if (fabsf(v.x - player.x) < (v.w + player.w) * 0.5f - 6.0f &&
            fabsf(v.y - player.y) < (v.h + player.h) * 0.5f - 6.0f) {
            endRun("You crashed into traffic.", true);
            return;
        }
    }

    if (fuel <= 0.0f) {
        fuel = 0.0f;
        endRun("You ran out of fuel.", false);
        return;
    }

    // --- level progression ---
    int newLevel = std::min(MAX_LEVEL, 1 + (int)(score / POINTS_PER_LEVEL));
    if (newLevel > level) {
        level = newLevel;
        cruiseSpeed  = cruiseForLevel(level);
        trafficSpeed = cruiseSpeed * 0.42f;
        levelBanner  = 2.4f;
    }
}

static void updateCrash(float dt) {
    speed = std::max(0.0f, speed - (exploded ? 1100.0f : 260.0f) * dt);
    if (exploded) {
        player.tilt += crashSpin * dt;
        crashSpin *= 1.0f / (1.0f + 3.0f * dt);
    } else {
        player.tilt *= 1.0f / (1.0f + 6.0f * dt);
    }
    scrollWorld(speed * dt);
    moveTraffic(dt);
    smokeTimer -= dt;
    if (exploded && smokeTimer <= 0.0f) {
        addParticle(player.x + frand(-10, 10), player.y + frand(-10, 20), frand(-20, 20), frand(20, 50),
                    frand(1.0f, 1.6f), frand(6, 10), 22, 0.45f, 0x475569, false);
        smokeTimer = 0.05f;
    }
    stateTimer -= dt;
    if (stateTimer <= 0.0f) finishRun();
}

static void updateGameOver(float dt) {
    speed = 0.0f;
    moveTraffic(dt);                                       // traffic drives away
    smokeTimer -= dt;
    if (exploded && smokeTimer <= 0.0f) {
        addParticle(player.x + frand(-8, 8), player.y + frand(0, 20), frand(-10, 10), frand(25, 45),
                    frand(1.2f, 1.8f), frand(5, 8), 18, 0.35f, 0x475569, false);
        smokeTimer = 0.12f;
    }
}

static void update(float dt) {
    globalTime += dt;
    if (state == PAUSED) return;

    shakeTime   = std::max(0.0f, shakeTime - dt);
    levelBanner = std::max(0.0f, levelBanner - dt);
    goTimer     = std::max(0.0f, goTimer - dt);

    switch (state) {
        case MENU:
            scrollWorld(240.0f * dt);
            break;
        case COUNTDOWN:
            countdown -= dt;
            exhaustTimer -= dt;
            if (exhaustTimer <= 0.0f) { emitExhaust(-30.0f); exhaustTimer = 0.12f; }
            if (countdown <= 0.0f) {
                state = PLAYING;
                speed = cruiseSpeed * 0.6f;
                goTimer = 0.9f;
            }
            break;
        case PLAYING:   updatePlaying(dt);  break;
        case CRASHING:  updateCrash(dt);    break;
        case GAME_OVER: updateGameOver(dt); break;
        default: break;
    }
    updateParticles(dt);
}

// =====================================================================
//  15. RENDERING
// =====================================================================
static void drawWorld() {
    drawGrass();
    drawRoad();
    drawSpeedStreaks();
    drawProps();
    drawPickups();
    for (size_t i = 0; i < traffic.size(); ++i) drawVehicle(traffic[i]);
    if (state != MENU) drawPlayer();
    drawLamps(false);
    drawParticles(false);                 // smoke (normal blending)
    if (nightMode) drawNightLighting();
    drawParticles(true);                  // fire & sparks (additive glow)
}

static void renderFrame() {
    glClear(GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glPushMatrix();
    if (shakeTime > 0.0f) {               // camera shake after a crash
        float m = shakeTime * 16.0f;
        glTranslatef(frand(-m, m), frand(-m, m), 0.0f);
    }
    drawWorld();
    glPopMatrix();

    if (state != MENU) drawHUD();

    switch (state) {
        case MENU:      drawMenu();      break;
        case COUNTDOWN: drawCountdown(); break;
        case PAUSED:    drawPause();     break;
        case GAME_OVER: drawGameOver();  break;
        default: break;
    }
    if (state == PLAYING && goTimer > 0.0f) drawGo();
}

static void display() {
    renderFrame();
    glutSwapBuffers();
}

// keeps the 1000x700 canvas at the correct aspect ratio (letterboxing)
static void reshape(int w, int h) {
    if (h == 0) h = 1;
    float target = (float)WIN_W / WIN_H;
    int vw = w, vh = h;
    if ((float)w / h > target) vw = (int)(h * target);
    else                       vh = (int)(w / target);
    glViewport((w - vw) / 2, (h - vh) / 2, vw, vh);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, WIN_W, 0.0, WIN_H);
    glMatrixMode(GL_MODELVIEW);
}

static void timer(int) {
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = clampf((now - lastTick) / 1000.0f, 0.0f, 0.05f);
    lastTick = now;
    update(dt);
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);           // ~60 frames per second
}

// =====================================================================
//  16. INPUT
// =====================================================================
static void toggleFullscreen() {
    fullscreen = !fullscreen;
    if (fullscreen) glutFullScreen();
    else { glutReshapeWindow(WIN_W, WIN_H); glutPositionWindow(80, 60); }
}

static void keyboardDown(unsigned char key, int, int) {
    switch (key) {
        case 27: std::exit(0); break;                              // ESC
        case 13: case ' ':
            if (state == MENU || state == GAME_OVER) resetGame();
            break;
        case 'p': case 'P':
            if (state == PLAYING) state = PAUSED;
            else if (state == PAUSED) state = PLAYING;
            break;
        case 'r': case 'R':
            if (state == PAUSED || state == GAME_OVER || state == PLAYING) resetGame();
            break;
        case 'm': case 'M':
            if (state == PAUSED || state == GAME_OVER) goToMenu();
            break;
        case 'n': case 'N': nightMode = !nightMode; break;
        case 'f': case 'F': toggleFullscreen(); break;
        case 'a': case 'A': holdLeft  = true; break;
        case 'd': case 'D': holdRight = true; break;
        case 'w': case 'W': holdUp    = true; break;
        case 's': case 'S': holdDown  = true; break;
        default: break;
    }
}

static void keyboardUp(unsigned char key, int, int) {
    switch (key) {
        case 'a': case 'A': holdLeft  = false; break;
        case 'd': case 'D': holdRight = false; break;
        case 'w': case 'W': holdUp    = false; break;
        case 's': case 'S': holdDown  = false; break;
        default: break;
    }
}

static void specialDown(int key, int, int) {
    switch (key) {
        case GLUT_KEY_LEFT:  holdLeft  = true; break;
        case GLUT_KEY_RIGHT: holdRight = true; break;
        case GLUT_KEY_UP:    holdUp    = true; break;
        case GLUT_KEY_DOWN:  holdDown  = true; break;
        default: break;
    }
}

static void specialUp(int key, int, int) {
    switch (key) {
        case GLUT_KEY_LEFT:  holdLeft  = false; break;
        case GLUT_KEY_RIGHT: holdRight = false; break;
        case GLUT_KEY_UP:    holdUp    = false; break;
        case GLUT_KEY_DOWN:  holdDown  = false; break;
        default: break;
    }
}

// =====================================================================
//  17. INITIALISATION & MAIN
// =====================================================================
static void initGL() {
    const float bg[3] = { 0x0B / 255.0f, 0x12 / 255.0f, 0x20 / 255.0f };
    glClearColor(bg[0], bg[1], bg[2], 1.0f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    glEnable(GL_MULTISAMPLE);
    glShadeModel(GL_SMOOTH);
}

int main(int argc, char** argv) {
    std::srand((unsigned)std::time(NULL));
    glutInit(&argc, argv);

    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_MULTISAMPLE);
    if (!glutGet(GLUT_DISPLAY_MODE_POSSIBLE))              // fall back if no MSAA
        glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);

    glutInitWindowSize(WIN_W, WIN_H);
    glutInitWindowPosition(80, 60);
    glutCreateWindow("Highway Rush - OpenGL Car Racing");

    initGL();
    loadHighScore();
    initScenery();
    player.x = laneCenter(1);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboardDown);
    glutKeyboardUpFunc(keyboardUp);
    glutSpecialFunc(specialDown);
    glutSpecialUpFunc(specialUp);
    glutIgnoreKeyRepeat(1);

    lastTick = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16, timer, 0);
    glutMainLoop();
    return 0;
}
