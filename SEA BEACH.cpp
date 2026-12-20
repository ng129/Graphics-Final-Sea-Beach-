/* ==========================================================================
   SEA BEACH LANDSCAPE (Continuous OpenGL + GLUT)
   Extracted from the Beach portion of journey_five_landscapes.cpp[cite: 1]:
   - No multi-landscape blending, welcome signs, fade transitions, or HUD/speed
   - Keeps continuous parallax scrolling, sea/surf/boats, traffic, rain,
     lightning, and day/night controls[cite: 1]
   ========================================================================== */
#ifdef _WIN32
#include <windows.h>
#endif
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif
#include <cmath>
#include <cstdlib>

const int   W = 1280, H = 720;
const float PI = 3.14159265f;
const float GY = 300;
const float ROAD_B = 45, ROAD_T = 180;
const float CARX = 380;
const float SEA_BOT = GY - 78;

// ------------------------------- state ---------------------------------
float dist = 900, speed = 0, targetSpeed = 260, trafficMul = 1;
bool  stopped = false;
float tNow = 0, night = 0, nightT = 0, rain = 0, rainT = 0, flash = 0;
int   strikeId = 0;
float hz[3] = {1.0f, 0.90f, 0.70f};

// ------------------------------- helpers -------------------------------
float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
float lerp(float a, float b, float t) { return a + (b - a) * t; }
unsigned hsh(int a, int b) {
    unsigned x = (unsigned)a * 374761393u + (unsigned)b * 668265263u;
    x = (x ^ (x >> 13)) * 1274126177u;
    return x ^ (x >> 16);
}
float hf(int a, int b = 0) { return (hsh(a, b) & 0xFFFF) / 65535.0f; }

// ---------------- colour with night / rain tint ------------------------
float tR = 1, tG = 1, tB = 1, dsat = 0, dk = 1;
void updateTint() {
    tR = lerp(1, 0.28f, night);
    tG = lerp(1, 0.34f, night);
    tB = lerp(1, 0.52f, night);
    dsat = rain * 0.5f;
    dk = 1 - 0.16f * rain;
}
void col(float r, float g, float b, float a = 1) {
    r *= tR; g *= tG; b *= tB;
    float m = (r + g + b) / 3;
    r = lerp(r, m, dsat); g = lerp(g, m, dsat); b = lerp(b, m, dsat);
    glColor4f(r * dk, g * dk, b * dk, a);
}
void colHaze(float r, float g, float b, float k) {
    col(lerp(r, hz[0], k), lerp(g, hz[1], k), lerp(b, hz[2], k));
}
void additive(bool on) {
    glBlendFunc(GL_SRC_ALPHA, on ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA);
}

// ------------------------------ shapes ----------------------------------
void rect(float x, float y, float w, float h) {
    glBegin(GL_QUADS);
    glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();
}
void tri(float a, float b, float c, float d, float e, float f) {
    glBegin(GL_TRIANGLES);
    glVertex2f(a, b); glVertex2f(c, d); glVertex2f(e, f);
    glEnd();
}
void ell(float cx, float cy, float rx, float ry, int n = 24) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= n; i++) {
        float a = 2 * PI * i / n;
        glVertex2f(cx + cosf(a) * rx, cy + sinf(a) * ry);
    }
    glEnd();
}
void circ(float cx, float cy, float r, int n = 24) { ell(cx, cy, r, r, n); }
void dome(float cx, float by, float rx, float ry, int n = 24) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, by);
    for (int i = 0; i <= n; i++) {
        float a = PI * i / n;
        glVertex2f(cx + cosf(a) * rx, by + sinf(a) * ry);
    }
    glEnd();
}
void line(float a, float b, float c, float d, float w) {
    glLineWidth(w);
    glBegin(GL_LINES); glVertex2f(a, b); glVertex2f(c, d); glEnd();
}

// =========================== SKY & ATMOSPHERE ============================
void drawSky() {
    float skyT[3] = {0.08f, 0.52f, 0.93f};
    float skyB[3] = {1.00f, 0.90f, 0.70f};
    glBegin(GL_QUADS);
    col(skyT[0], skyT[1], skyT[2]); glVertex2f(0, H); glVertex2f(W, H);
    col(skyB[0], skyB[1], skyB[2]); glVertex2f(W, GY - 30); glVertex2f(0, GY - 30);
    glEnd();
}
void drawStars() {
    float a = night * (1 - rain);
    if (a < 0.02f) return;
    glPointSize(2);
    glBegin(GL_POINTS);
    for (int i = 0; i < 110; i++) {
        glColor4f(1, 1, 0.9f, a * (0.55f + 0.45f * sinf(tNow * 2 + i * 1.7f)));
        glVertex2f(hf(i, 200) * W, GY + 30 + hf(i, 201) * (H - GY - 30));
    }
    glEnd();
}
void drawCelestial() {
    float va = 1 - rain * 0.85f;
    float sunY = 560 - 420 * night;
    if (night < 0.97f) {
        additive(true);
        for (int i = 0; i < 10; i++) {
            glColor4f(1, 0.85f, 0.5f, 0.045f * va * (1 - night));
            circ(980, sunY, 130 - i * 11, 40);
        }
        additive(false);
        glColor4f(1, 0.96f, 0.72f, va * (1 - night));
        circ(980, sunY, 38, 36);
    }
    float moonY = 560 - 420 * (1 - night);
    if (night > 0.03f) {
        float a = night * (1 - rain * 0.8f);
        additive(true);
        glColor4f(0.7f, 0.8f, 1, 0.12f * a); circ(300, moonY, 70, 30); circ(300, moonY, 52, 30);
        additive(false);
        glColor4f(0.96f, 0.96f, 0.86f, a); circ(300, moonY, 30, 30);
        glColor4f(0.8f, 0.8f, 0.72f, a);
        circ(290, moonY + 8, 6); circ(309, moonY - 7, 8); circ(296, moonY - 14, 4);
    }
}
void cloud(float x, float y, float s) {
    circ(x, y, 28 * s);
    circ(x + 30 * s, y + 12 * s, 35 * s);
    circ(x + 68 * s, y, 28 * s);
    circ(x + 30 * s, y - 8 * s, 28 * s);
    rect(x, y - 28 * s, 68 * s, 20 * s);
}
void drawClouds() {
    for (int i = 0; i < 8; i++) {
        float L = W + 500;
        float x = fmodf(hf(i, 2) * L + tNow * (6 + 4 * hf(i, 1)) - dist * 0.03f * (0.5f + hf(i, 3)), L);
        if (x < 0) x += L;
        x -= 250;
        col(1, 1, 1, 1);
        cloud(x, 440 + hf(i, 4) * 200, 0.8f + hf(i, 5) * 0.9f);
    }
}
void drawBirds() {
    float va = (1 - night) * (1 - rain);
    if (va < 0.05f) return;
    glColor4f(0.12f, 0.12f, 0.15f, va);
    glLineWidth(2);
    for (int i = 0; i < 7; i++) {
        float x = fmodf(hf(i, 9) * 2000 + tNow * (35 + hf(i, 8) * 20), W + 300) - 150;
        float y = 470 + hf(i, 7) * 160 + sinf(tNow * 0.8f + i) * 15;
        float f = sinf(tNow * 7 + i * 2), s = 7 + hf(i, 6) * 4;
        glBegin(GL_LINE_STRIP);
        glVertex2f(x - 2 * s, y + f * s);
        glVertex2f(x - s, y + f * s * 0.3f + 2);
        glVertex2f(x, y);
        glVertex2f(x + s, y + f * s * 0.3f + 2);
        glVertex2f(x + 2 * s, y + f * s);
        glEnd();
    }
    glLineWidth(1);
}

// =========================== BEACH OBJECTS =============================
void palm(float h, float lean, int id) {
    col(0.5f, 0.36f, 0.2f);
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= 8; i++) {
        float t = i / 8.0f, x = lean * t * t, y = h * t, w = 6 - 3 * t;
        glVertex2f(x - w, y); glVertex2f(x + w, y);
    }
    glEnd();
    float tx = lean, ty = h, sw = sinf(tNow * 1.5f + id) * 4;
    for (int i = 0; i < 7; i++) {
        float a = PI * (0.08f + 0.84f * i / 6.0f), len = 52 + 8 * (i % 2);
        float mx = tx + cosf(a) * len * 0.5f, my = ty + sinf(a) * len * 0.5f + 6;
        float ex = tx + cosf(a) * len + sw, ey = ty + sinf(a) * len * 0.5f - 18;
        if (i % 2) col(0.16f, 0.5f, 0.2f); else col(0.24f, 0.62f, 0.26f);
        tri(tx, ty, mx, my + 7, ex, ey);
        tri(tx, ty, mx, my - 2, ex, ey);
    }
    col(0.4f, 0.28f, 0.12f);
    circ(tx - 4, ty - 4, 4, 10);
    circ(tx + 5, ty - 5, 4, 10);
}
void umbrella(int id, float h) {
    float c[3][3][3] = {
        {{0.95f, 0.25f, 0.25f}, {1, 1, 1}, {0, 0, 0}},
        {{0.20f, 0.50f, 0.90f}, {1, 1, 1}, {0, 0, 0}},
        {{1.00f, 0.75f, 0.15f}, {1, 0.45f, 0.15f}, {0, 0, 0}}
    };
    col(0.6f, 0.5f, 0.4f); rect(-2, 0, 4, h);
    for (int i = 0; i < 6; i++) {
        float a0 = PI * i / 6, a1 = PI * (i + 1) / 6;
        const float* cc = c[id % 3][i % 2];
        col(cc[0], cc[1], cc[2]);
        glBegin(GL_TRIANGLES);
        glVertex2f(0, h);
        glVertex2f(cosf(a0) * 46, h + sinf(a0) * 26);
        glVertex2f(cosf(a1) * 46, h + sinf(a1) * 26);
        glEnd();
    }
    col(0.95f, 0.95f, 0.85f); rect(24, 2, 28, 5);
    col(0.2f, 0.6f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(48, 7); glVertex2f(53, 7); glVertex2f(66, 30); glVertex2f(61, 30);
    glEnd();
}
void sandcastle() {
    col(0.88f, 0.74f, 0.5f);
    rect(-26, 0, 52, 22);
    rect(-32, 0, 12, 34);
    rect(20, 0, 12, 34);
    for (int i = 0; i < 3; i++) {
        rect(-32 + i * 5, 34, 3, 4);
        rect(20 + i * 5, 34, 3, 4);
    }
    col(0.8f, 0.2f, 0.2f);
    line(0, 22, 0, 44, 2);
    tri(0, 44, 0, 36, 12, 40);
}
void lifeguard() {
    col(0.5f, 0.35f, 0.2f);
    rect(-18, 0, 4, 30); rect(14, 0, 4, 30);
    line(-16, 4, 16, 26, 2); line(16, 4, -16, 26, 2);
    col(0.9f, 0.9f, 0.9f); rect(-24, 30, 48, 32);
    col(0.9f, 0.2f, 0.2f); rect(-24, 40, 48, 8);
    col(0.9f, 0.2f, 0.2f); tri(-30, 62, 30, 62, 0, 82);
    if (night > 0.1f) glColor4f(1, 0.86f, 0.45f, 0.3f + 0.7f * night); else col(0.6f, 0.8f, 0.93f);
    rect(-8, 34, 16, 12);
}
void lighthouse() {
    for (int i = 0; i < 4; i++) {
        if (i % 2) colHaze(0.95f, 0.95f, 0.95f, 0.2f);
        else colHaze(0.85f, 0.2f, 0.2f, 0.2f);
        rect(-8 + i, i * 20, 16 - 2 * i, 20);
    }
    colHaze(1, 0.95f, 0.6f, 0.1f); rect(-6, 80, 12, 8);
    colHaze(0.3f, 0.3f, 0.35f, 0.2f); tri(-8, 88, 8, 88, 0, 100);
    if (night > 0.1f) {
        float s = sinf(tNow * 0.9f);
        additive(true);
        glBegin(GL_TRIANGLES);
        glColor4f(1, 0.95f, 0.6f, 0.4f * night); glVertex2f(0, 84);
        glColor4f(1, 0.95f, 0.6f, 0); glVertex2f(300 * s, 84 + 40 + 30 * s); glVertex2f(300 * s, 84 - 25);
        glEnd();
        additive(false);
    }
}

// ------------------------- continuous beach layers ---------------------
void drawFarBeach() {
    float camL = dist - CARX, cw = 200, L0 = 0.12f * camL;
    int k0 = (int)floorf((L0 - 250) / cw), k1 = (int)floorf((L0 + W + 250) / cw);
    for (int k = k0; k <= k1; k++) {
        float x = (k + 0.5f) * cw - L0;
        float r1 = hf(k, 50), r2 = hf(k, 51), r3 = hf(k, 52);
        glPushMatrix();
        glTranslatef(x, GY, 0);
        if (r3 > 0.82f) lighthouse();
        else if (r1 > 0.55f) {
            colHaze(0.45f, 0.65f, 0.6f, 0.5f);
            dome(0, 0, 120, 18 + 22 * r2, 24);
        }
        glPopMatrix();
    }
}
void drawMidBeach() {
    float camL = dist - CARX, cw = 130, L0 = 0.40f * camL;
    int k0 = (int)floorf((L0 - 250) / cw), k1 = (int)floorf((L0 + W + 250) / cw);
    for (int k = k0; k <= k1; k++) {
        float x = (k + 0.5f) * cw - L0;
        float r1 = hf(k, 30), r2 = hf(k, 31), r3 = hf(k, 32);
        glPushMatrix();
        glTranslatef(x, GY - 2, 0);
        colHaze(0.88f, 0.8f, 0.55f, 0.3f);
        dome(0, -4, 110, 12 + 10 * r1, 20);
        if (r1 > 0.35f) {
            glPushMatrix();
            glTranslatef(r2 * 40 - 20, 4, 0);
            glScalef(0.45f, 0.45f, 1);
            palm(70, 18 * (r3 - 0.5f) * 2, k);
            glPopMatrix();
        }
        glPopMatrix();
    }
}
void drawNearBeach() {
    float camL = dist - CARX, cw = 190, L0 = camL;
    int k0 = (int)floorf((L0 - 250) / cw), k1 = (int)floorf((L0 + W + 250) / cw);
    for (int k = k0; k <= k1; k++) {
        float x = (k + 0.5f) * cw - L0;
        float r1 = hf(k, 10), r2 = hf(k, 11), r3 = hf(k, 12);
        glPushMatrix();
        glTranslatef(x, ROAD_T + 8 + r3 * 14, 0);
        glPushMatrix(); glTranslatef(-50, 0, 0);
        if (r1 < 0.45f) palm(120 + 40 * r2, 24 * (r3 - 0.5f) * 2 + 10, k);
        else if (r1 < 0.8f) umbrella(k, 72);
        else if (r3 > 0.5f) lifeguard();
        else sandcastle();
        glPopMatrix();
        glPushMatrix(); glTranslatef(55, 0, 0);
        if (r2 < 0.4f) palm(110 + 30 * r3, -20, k + 1);
        else if (r2 < 0.75f) umbrella(k + 1, 66);
        else sandcastle();
        glPopMatrix();
        glPopMatrix();
    }
}
void drawFgBeach() {
    float camL = dist - CARX, cw = 75, L0 = 1.5f * camL;
    int k0 = (int)floorf((L0 - 250) / cw), k1 = (int)floorf((L0 + W + 250) / cw);
    for (int k = k0; k <= k1; k++) {
        float r1 = hf(k, 70), r2 = hf(k, 71), r3 = hf(k, 72);
        if (r2 > 0.62f) continue;
        float x = (k + 0.5f) * cw - L0;
        glPushMatrix();
        glTranslatef(x, 6 + r3 * 18, 0);
        col(0.75f, 0.7f, 0.35f);
        for (int i = 0; i < 5; i++) {
            float gx = (i - 2) * 4;
            tri(gx - 2, 0, gx + 2, 0, gx + (i - 2) * 3, 14 + 8 * hf(k, i));
        }
        if (r1 > 0.6f) {
            col(0.97f, 0.8f, 0.75f);
            dome(22, 0, 6, 5, 10);
        }
        glPopMatrix();
    }
}

// ==================== SAND, SEA, BOATS, ROAD =============================
void drawHaze() {
    glBegin(GL_QUAD_STRIP);
    col(hz[0], hz[1], hz[2], 0.6f); glVertex2f(0, GY); col(hz[0], hz[1], hz[2], 0); glVertex2f(0, GY + 110);
    col(hz[0], hz[1], hz[2], 0.6f); glVertex2f(W, GY); col(hz[0], hz[1], hz[2], 0); glVertex2f(W, GY + 110);
    glEnd();
}
void drawSand() {
    float g[3] = {0.93f, 0.82f, 0.58f};
    float b[3] = {1.00f, 0.90f, 0.70f};
    glBegin(GL_QUADS);
    col(lerp(g[0], b[0], 0.4f), lerp(g[1], b[1], 0.4f), lerp(g[2], b[2], 0.4f));
    glVertex2f(0, GY); glVertex2f(W, GY);
    col(g[0] * 0.8f, g[1] * 0.8f, g[2] * 0.8f);
    glVertex2f(W, 0); glVertex2f(0, 0);
    glEnd();
}
void drawSea() {
    glBegin(GL_QUADS);
    col(0.40f, 0.84f, 0.96f); glVertex2f(0, GY); glVertex2f(W, GY);
    col(0.04f, 0.46f, 0.76f); glVertex2f(W, SEA_BOT); glVertex2f(0, SEA_BOT);
    glEnd();

    float camL = dist - CARX;
    for (int k = (int)floorf((camL - 60) / 60); k <= (int)floorf((camL + W + 60) / 60); k++) {
        float x = k * 60 + 30 - camL;
        float y = SEA_BOT + (GY - SEA_BOT) * hf(k, 90);
        glColor4f(1, 1, 1, (0.5f + 0.5f * sinf(tNow * 2.5f + k * 1.7f)) * 0.5f * (1 - night * 0.6f));
        rect(x - 10, y, 20, 1.5f);
    }

    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= 64; i++) {
        float x = i * W / 64.0f;
        float y = SEA_BOT + sinf((camL + x) * 0.04f + tNow * 1.8f) * 3.5f;
        glColor4f(1, 1, 1, 0.8f * (1 - night * 0.5f)); glVertex2f(x, y + 3);
        glColor4f(1, 1, 1, 0.1f); glVertex2f(x, y - 9);
    }
    glEnd();
}
void drawBoats() {
    float camL = dist - CARX;
    for (int k = (int)floorf((camL - 300) / 380.0f); k <= (int)floorf((camL + W + 300) / 380.0f); k++) {
        if (hf(k, 77) > 0.7f) continue;
        float dir = hf(k, 79) < 0.5f ? -1.0f : 1.0f;
        float wx = k * 380.0f + 190 + tNow * (7 + 9 * hf(k, 78)) * dir;
        float x = wx - camL;
        if (x < -120 || x > W + 120) continue;
        float depth = hf(k, 80);
        float y = SEA_BOT + 10 + depth * fmaxf(0.0f, GY - SEA_BOT - 30);
        float sc = 0.55f + 0.6f * (1 - depth);

        glPushMatrix();
        glTranslatef(x, y + sinf(tNow * 1.6f + k) * 2.2f, 0);
        glRotatef(sinf(tNow * 1.2f + k * 2) * 2.5f, 0, 0, 1);
        glScalef(sc, sc, 1);
        glColor4f(1, 1, 1, 0.35f); ell(0, -8, 38, 3, 12);
        col(0.45f, 0.28f, 0.15f);
        glBegin(GL_QUADS); glVertex2f(-34, 6); glVertex2f(34, 6); glVertex2f(24, -8); glVertex2f(-24, -8); glEnd();
        col(0.9f, 0.9f, 0.9f); rect(-30, 3, 60, 2.5f);
        col(0.35f, 0.25f, 0.18f); rect(-1, 6, 2, 54);
        if (hf(k, 81) < 0.5f) col(0.97f, 0.97f, 0.97f); else col(0.95f, 0.45f, 0.2f);
        tri(2, 10, 2, 58, 28, 10);
        col(0.95f, 0.95f, 0.9f); tri(-2, 12, -2, 48, -22, 12);
        glPopMatrix();
    }
}
void drawRoad() {
    float camL = dist - CARX;
    float r[3] = {0.36f, 0.33f, 0.31f};
    glBegin(GL_QUADS);
    col(r[0] * 1.12f, r[1] * 1.12f, r[2] * 1.12f); glVertex2f(0, ROAD_T); glVertex2f(W, ROAD_T);
    col(r[0] * 0.9f, r[1] * 0.9f, r[2] * 0.9f); glVertex2f(W, ROAD_B); glVertex2f(0, ROAD_B);
    glEnd();
    col(0.66f, 0.64f, 0.6f); rect(0, ROAD_T, W, 8);
    col(0.5f, 0.48f, 0.46f); rect(0, ROAD_T + 5, W, 3);
    col(0.6f, 0.58f, 0.55f); rect(0, ROAD_B - 5, W, 5);
    col(0.95f, 0.78f, 0.2f); rect(0, 132, W, 2.2f); rect(0, 137, W, 2.2f);
    col(0.9f, 0.9f, 0.9f, 0.7f); rect(0, ROAD_B + 3, W, 2); rect(0, ROAD_T - 5, W, 2);
    col(0.95f, 0.95f, 0.95f, 0.9f);
    float st = 90;
    for (float wx = floorf(camL / st) * st; wx < camL + W + st; wx += st) rect(wx - camL, 89, 46, 3);

    if (rain > 0.05f) {
        for (int k = (int)floorf((camL - 100) / 240); k <= (int)floorf((camL + W + 100) / 240); k++) {
            if (hf(k, 60) > 0.7f) continue;
            glColor4f(0.7f, 0.78f, 0.92f, 0.4f * rain * (1 - night * 0.6f));
            ell(k * 240 + 120 - camL, 56 + hf(k, 61) * 110, 44 + 20 * hf(k, 62), 4 + 2 * hf(k, 63));
        }
    }
}

// ============================== CARS ======================================
void wheel(float x, float y, float r, float ang) {
    glPushMatrix(); glTranslatef(x, y, 0);
    col(0.08f, 0.08f, 0.09f); circ(0, 0, r, 20);
    col(0.75f, 0.77f, 0.8f); circ(0, 0, r * 0.62f, 16);
    glRotatef(-ang, 0, 0, 1);
    col(0.35f, 0.36f, 0.4f); glLineWidth(2);
    glBegin(GL_LINES);
    for (int i = 0; i < 3; i++) {
        float a = i * PI / 3;
        glVertex2f(cosf(a) * r * 0.58f, sinf(a) * r * 0.58f);
        glVertex2f(-cosf(a) * r * 0.58f, -sinf(a) * r * 0.58f);
    }
    glEnd();
    col(0.3f, 0.3f, 0.34f); circ(0, 0, r * 0.16f, 8);
    glPopMatrix();
}
void beam(float x, float y, float len, float spread) {
    additive(true);
    glBegin(GL_TRIANGLES);
    glColor4f(1, 0.95f, 0.7f, 0.5f); glVertex2f(x, y);
    glColor4f(1, 0.95f, 0.7f, 0); glVertex2f(x + len, y - spread * 0.7f); glVertex2f(x + len, y + spread);
    glEnd();
    glColor4f(1, 0.95f, 0.7f, 0.5f); circ(x, y, 12, 14);
    additive(false);
}
void drawCar(float x, float y, float sc, int dir, int type, const float* c, float wang, bool lights, bool player) {
    glPushMatrix(); glTranslatef(x, y, 0); glScalef(sc * dir, sc, 1);
    glColor4f(0, 0, 0, 0.28f); ell(0, 1, type == 1 ? 112 : 80, 5, 20);
    if (type == 1) {
        col(c[0], c[1], c[2]); rect(-115, 14, 230, 60);
        col(c[0] * 0.75f, c[1] * 0.75f, c[2] * 0.75f); rect(-115, 14, 230, 10);
        col(1, 1, 1); rect(-115, 30, 230, 3);
        for (int i = 0; i < 6; i++) { col(0.55f, 0.78f, 0.92f); rect(-98 + i * 30, 42, 24, 22); }
        col(0.55f, 0.78f, 0.92f); rect(86, 38, 24, 28);
        col(0.25f, 0.28f, 0.3f); rect(-115, 72, 230, 3);
        col(0.82f, 0.82f, 0.85f); rect(-40, 75, 60, 6);
        wheel(-72, 16, 16, wang); wheel(72, 16, 16, wang);
        glColor4f(1, 0.95f, 0.7f, 1); rect(110, 22, 6, 8);
        glColor4f(0.9f, 0.1f, 0.1f, 1); rect(-117, 22, 4, 10);
        if (lights) beam(116, 26, 230, 70);
    } else {
        float cb = (type == 2) ? 62 : 56;
        col(c[0], c[1], c[2]);
        glBegin(GL_POLYGON);
        glVertex2f(-76, 14); glVertex2f(76, 14); glVertex2f(78, 26); glVertex2f(70, 35); glVertex2f(-70, 35); glVertex2f(-78, 26);
        glEnd();
        if (type == 2) { glBegin(GL_POLYGON); glVertex2f(-64, 35); glVertex2f(-60, cb); glVertex2f(40, cb); glVertex2f(54, 35); glEnd(); }
        else { glBegin(GL_POLYGON); glVertex2f(-46, 35); glVertex2f(-32, cb); glVertex2f(30, cb); glVertex2f(52, 35); glEnd(); }
        col(c[0] * 0.72f, c[1] * 0.72f, c[2] * 0.72f); rect(-76, 14, 152, 6);
        col(0.55f, 0.78f, 0.92f);
        float lf = (type == 2) ? -54 : -40;
        glBegin(GL_POLYGON); glVertex2f(lf, 37); glVertex2f(lf + 11, cb - 4); glVertex2f(-3, cb - 4); glVertex2f(-3, 37); glEnd();
        glBegin(GL_POLYGON); glVertex2f(2, 37); glVertex2f(2, cb - 4); glVertex2f(27, cb - 4); glVertex2f(44, 37); glEnd();
        col(0, 0, 0, 0.25f); line(-3, 15, -3, 36, 1.5f);
        if (player) {
            col(0.9f, 0.7f, 0.55f); circ(16, cb - 13, 5, 12);
            col(0.15f, 0.15f, 0.2f); dome(16, cb - 12, 5.5f, 5, 10);
            col(0.2f, 0.2f, 0.22f); rect(-34, cb, 66, 3);
            col(0.55f, 0.32f, 0.15f); rect(-30, cb + 3, 36, 18);
            col(0.3f, 0.18f, 0.08f); rect(-20, cb + 3, 3, 18); rect(-2, cb + 3, 3, 18); rect(-16, cb + 21, 10, 3);
            col(0.95f, 0.75f, 0.2f); rect(10, cb + 3, 18, 12);
        }
        wheel(-46, 14, 14, wang); wheel(48, 14, 14, wang);
        glColor4f(1, 0.95f, 0.7f, 1); rect(72, 22, 6, 8);
        glColor4f(0.9f, 0.1f, 0.1f, 1); rect(-79, 22, 4, 8);
        if (lights) beam(78, 26, 220, 60);
    }
    glPopMatrix();
}
bool lightsOn() { return night > 0.35f || rain > 0.6f; }

struct Car { float wx, vb, v, wheel; int lane, type; float c[3]; };
const int NC = 7;
Car cars[NC];
const float RING = 2700;
float CCOL[8][3] = {
    {0.90f, 0.25f, 0.20f}, {0.20f, 0.45f, 0.85f}, {0.95f, 0.78f, 0.15f}, {0.25f, 0.70f, 0.40f},
    {0.88f, 0.88f, 0.90f}, {0.62f, 0.28f, 0.70f}, {0.95f, 0.50f, 0.15f}, {0.15f, 0.20f, 0.30f}
};
float pwheel = 0;

void initTraffic() {
    float camL = dist - CARX;
    float vb[NC] = {170, 320, 460, -200, -300, -420, -540};
    int lane[NC] = {1, 1, 1, 2, 2, 2, 2}, type[NC] = {0, 1, 2, 0, 2, 1, 0};
    for (int i = 0; i < NC; i++) {
        Car& c = cars[i];
        c.lane = lane[i]; c.type = type[i]; c.vb = vb[i]; c.v = vb[i]; c.wheel = 0;
        int n = lane[i] == 1 ? i : i - 3;
        float span = lane[i] == 1 ? RING / 3 : RING / 4;
        c.wx = camL - 700 + n * span + hf(i, 300) * 120;
        for (int j = 0; j < 3; j++) c.c[j] = CCOL[(i * 3 + 1) % 8][j];
    }
}
void updateTraffic(float dt) {
    float camL = dist - CARX;
    for (int i = 0; i < NC; i++) cars[i].v = cars[i].vb * trafficMul;
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < NC; i++) for (int j = 0; j < NC; j++) {
            if (i == j || cars[i].lane != cars[j].lane) continue;
            float dir = cars[i].vb > 0 ? 1.0f : -1.0f;
            float d = fmodf((cars[j].wx - cars[i].wx) * dir + RING * 8, RING);
            if (d < 300) {
                float m = fabsf(cars[j].v) * (d < 230 ? 0.85f : 1.0f);
                if (fabsf(cars[i].v) > m) cars[i].v = m * dir;
            }
        }
    for (int i = 0; i < NC; i++) {
        Car& c = cars[i];
        c.wx += c.v * dt;
        c.wheel += fabsf(c.v) * dt * 4.1f;
        float xs = c.wx - camL;
        if (xs < -800) c.wx += RING;
        else if (xs >= -800 + RING) c.wx -= RING;
    }
}
void drawLane(int lane, float yb, float sc) {
    float camL = dist - CARX;
    for (int i = 0; i < NC; i++) if (cars[i].lane == lane) {
        float x = cars[i].wx - camL;
        if (x < -300 || x > W + 300) continue;
        drawCar(x, yb, sc, cars[i].vb > 0 ? 1 : -1, cars[i].type, cars[i].c, cars[i].wheel, lightsOn(), false);
    }
}
struct Puff { float wx, y, age; };
Puff pf[14]; int pfi = 0; float puffT = 0;

void drawPlayer() {
    float bounce = (sinf(tNow * 18) * 1.2f + sinf(tNow * 7) * 0.7f) * speed / 800.0f;
    float pc[3] = {0.85f, 0.1f, 0.15f};
    drawCar(CARX, 52 + bounce, 1, 1, 0, pc, pwheel, lightsOn(), true);
}
void drawPuffs() {
    float camL = dist - CARX;
    for (int i = 0; i < 14; i++) if (pf[i].age < 1.2f) {
        col(0.72f, 0.72f, 0.74f, 0.32f * (1 - pf[i].age / 1.2f));
        circ(pf[i].wx - camL, pf[i].y + pf[i].age * 16, 3 + pf[i].age * 12, 10);
    }
}

// ============================== RAIN ======================================
const int ND = 800;
struct Drop { float x, y, l, v, landY, sx, sy, sp; } dr[ND];
void resetDrop(Drop& d) {
    d.x = 50 + rand() % (W + 150);
    d.y = H + rand() % 120;
    d.landY = 8 + rand() % 292;
    d.sp = 0;
}
void initRain() {
    for (int i = 0; i < ND; i++) {
        Drop& d = dr[i];
        resetDrop(d);
        d.y = (float)(rand() % H);
        d.l = 12.0f + rand() % 14;
        d.v = 700.0f + rand() % 400;
        d.sx = d.sy = 0;
    }
    for (int i = 0; i < 14; i++) pf[i].age = 2;
}
void updateRain(float dt) {
    int n = (int)(ND * rain);
    for (int i = 0; i < n; i++) {
        Drop& d = dr[i];
        d.y -= d.v * dt;
        d.x -= 150 * dt;
        if (d.y <= d.landY) { d.sx = d.x; d.sy = d.landY; resetDrop(d); d.sp = 0.001f; }
        if (d.sp > 0) { d.sp += dt; if (d.sp > 0.35f) d.sp = 0; }
    }
    if (rain > 0.7f && (rand() % 1000) < dt * 140) { flash = 1; strikeId++; }
    flash = fmaxf(0.0f, flash - dt * 2.5f);
}
void drawRain() {
    int n = (int)(ND * rain);
    if (n <= 0) return;
    glLineWidth(1.3f);
    glBegin(GL_LINES);
    for (int i = 0; i < n; i++) {
        glColor4f(0.78f, 0.85f, 1, 0.5f * rain);
        glVertex2f(dr[i].x, dr[i].y);
        glVertex2f(dr[i].x + dr[i].l * 0.2f, dr[i].y + dr[i].l);
    }
    glEnd();
    glLineWidth(1);
    for (int i = 0; i < n; i++) if (dr[i].sp > 0) {
        float r = 3 + dr[i].sp * 40;
        glColor4f(0.85f, 0.9f, 1, (1 - dr[i].sp / 0.35f) * 0.5f);
        glBegin(GL_LINE_LOOP);
        for (int j = 0; j < 12; j++) {
            float a = 2 * PI * j / 12;
            glVertex2f(dr[i].sx + cosf(a) * r, dr[i].sy + sinf(a) * r * 0.35f);
        }
        glEnd();
    }
}
void drawLightning() {
    if (flash <= 0.01f) return;
    if (flash > 0.6f) {
        float x = 200 + hf(strikeId, 1) * 800;
        glLineWidth(3);
        glColor4f(1, 1, 1, flash);
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= 10; i++) {
            glVertex2f(x, H - i * 42.0f);
            x += (hf(strikeId, i + 5) - 0.5f) * 60;
        }
        glEnd();
    }
    glColor4f(0.9f, 0.93f, 1, 0.35f * flash);
    rect(0, 0, W, H);
}

// ======================== UPDATE & RENDER =================================
void update(float dt) {
    tNow += dt;
    updateTint();
    float tgt = stopped ? 0 : targetSpeed;
    speed += (tgt - speed) * clampf((tgt < speed ? 3.0f : 1.6f) * dt, 0, 1);
    if (tgt == 0 && speed < 0.5f) speed = 0;
    dist += speed * dt;
    pwheel += speed * dt * 4.1f;

    night += (nightT - night) * clampf(dt * 0.8f, 0, 1);
    rain  += (rainT  - rain)  * clampf(dt * 0.8f, 0, 1);
    updateTraffic(dt);
    updateRain(dt);

    puffT += dt * (speed > 10 ? 2 + speed / 60 : 0);
    while (puffT > 1) {
        puffT -= 1;
        pf[pfi].wx = dist - 80;
        pf[pfi].y = 62;
        pf[pfi].age = 0;
        pfi = (pfi + 1) % 14;
    }
    for (int i = 0; i < 14; i++) pf[i].age += dt;
}
void render() {
    glClear(GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    drawSky();
    drawStars();
    drawCelestial();
    drawClouds();
    drawBirds();

    drawFarBeach();
    drawMidBeach();
    drawHaze();
    drawSand();
    drawSea();
    drawBoats();
    drawNearBeach();
    drawRoad();

    drawLane(2, 142, 0.82f);
    drawLane(1, 98, 0.9f);
    drawPuffs();
    drawPlayer();
    drawFgBeach();

    if (speed > 450) {
        glLineWidth(1.5f);
        glColor4f(1, 1, 1, (speed - 450) / 500 * 0.35f);
        glBegin(GL_LINES);
        for (int i = 0; i < 14; i++) {
            float y = ROAD_B + hf(i, 300) * (ROAD_T - ROAD_B);
            float x = fmodf(hf(i, 301) * W * 2 - tNow * speed * (1.2f + hf(i, 302)), W + 200);
            if (x < 0) x += W + 200;
            x -= 100;
            glVertex2f(x, y);
            glVertex2f(x + 60 + speed * 0.1f, y);
        }
        glEnd();
        glLineWidth(1);
    }

    drawRain();
    drawLightning();
}
void display() {
    static int last = 0;
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (now - last) / 1000.0f;
    last = now;
    if (dt > 0.05f) dt = 0.05f;
    if (dt < 0) dt = 0;
    update(dt);
    render();
    glutSwapBuffers();
}

// ============================== INPUT =====================================
void keyboard(unsigned char k, int, int) {
    switch (k) {
    case 27: exit(0);
    case 'r': case 'R': rainT = rainT > 0.5f ? 0.0f : 1.0f; break;
    case 'd': case 'D': nightT = nightT > 0.5f ? 0.0f : 1.0f; break;
    case ' ': stopped = !stopped; break;
    case 'f': case 'F': targetSpeed = 650; trafficMul = 2.0f; stopped = false; break;
    case 's': case 'S': targetSpeed = 110; trafficMul = 0.5f; stopped = false; break;
    case '+': case '=': trafficMul = clampf(trafficMul + 0.25f, 0.25f, 3.0f); break;
    case '-': case '_': trafficMul = clampf(trafficMul - 0.25f, 0.25f, 3.0f); break;
    }
}
void special(int k, int, int) {
    if (k == GLUT_KEY_UP)   { targetSpeed = clampf(targetSpeed + 60, 0, 800); stopped = false; }
    if (k == GLUT_KEY_DOWN) { targetSpeed = clampf(targetSpeed - 60, 0, 800); }
}
void reshape(int w, int h) {
    float s = w / (float)W < h / (float)H ? w / (float)W : h / (float)H;
    int vw = (int)(W * s), vh = (int)(H * s);
    glViewport((w - vw) / 2, (h - vh) / 2, vw, vh);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0, W, 0, H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
}
void timer(int) { glutPostRedisplay(); glutTimerFunc(16, timer, 0); }
void initGL() {
    glClearColor(0, 0, 0, 1);
    glEnable(GL_BLEND);
    additive(false);
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    initRain();
    initTraffic();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(W, H);
    glutInitWindowPosition(60, 40);
    glutCreateWindow("Sea Beach - Continuous OpenGL");
    initGL();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(special);
    glutTimerFunc(16, timer, 0);
    glutMainLoop();
    return 0;
}
