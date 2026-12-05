/*
 * ============================================================
 *  MOVING CARTOON CHARACTERS IN A JUNGLE BOOK
 *  2D Computer Graphics Mini Project
 * ============================================================
 *
 *  FEATURES IMPLEMENTED:
 *  ─────────────────────
 *  Graphics Primitives   : Points, Lines, Polygons, Circles
 *
 *  Graphics Algorithms   :
 *    1. DDA Line Algorithm         – used for rain streaks & vines
 *    2. Bresenham Line Algorithm   – used for tree trunks & ground
 *    3. Midpoint Circle Algorithm  – used for sun, moon, animal bodies
 *
 *  2D Transformations    :
 *    1. Translation  – Mowgli walks across screen; birds fly
 *    2. Rotation     – Jungle wheel / spinning flower petals
 *    3. Scaling      – Tree grows / shrinks (pulsing effect)
 *    4. Reflection   – Water reflection of trees
 *    5. Shear        – Wind shear on grass blades
 *
 *  Animation             :
 *    - Mowgli (stick-figure boy) walks left-to-right continuously
 *    - Baloo the Bear lumbers behind him
 *    - Birds fly across the sky
 *    - Sun moves across sky (day/night cycle)
 *    - Fireflies twinkle at night
 *    - Grass blades sway (shear transform)
 *    - Rain mode with DDA rain streaks
 *
 *  Compile & Run (macOS):
 *    g++ jungle_book_mac.cpp -o jungle_book \
 *        -framework OpenGL -framework GLUT -lm
 *    ./jungle_book
 *
 *  NOTE: If you see deprecation warnings on macOS 10.14+, they are harmless.
 *        The -DGL_SILENCE_DEPRECATION flag silences them:
 *    g++ jungle_book_mac.cpp -o jungle_book \
 *        -DGL_SILENCE_DEPRECATION \
 *        -framework OpenGL -framework GLUT -lm
 *
 *  Compile & Run (Linux):
 *    g++ jungle_book_mac.cpp -o jungle_book -lGL -lGLU -lglut -lm
 *    ./jungle_book
 *
 *  Compile & Run (Windows with MinGW + freeglut):
 *    g++ jungle_book_mac.cpp -o jungle_book.exe -lfreeglut -lopengl32 -lglu32 -lm
 *    jungle_book.exe
 *
 *  CONTROLS:
 *    R  – Toggle Rain
 *    N  – Toggle Night mode
 *    +  – Speed up animation
 *    -  – Slow down animation
 *    ESC – Quit
 * ============================================================
 */

// ── Suppress macOS OpenGL deprecation warnings (Mojave 10.14+) ──
#ifdef __APPLE__
  #define GL_SILENCE_DEPRECATION
  #include <GLUT/glut.h>      // macOS: GLUT ships as a framework
  #include <OpenGL/gl.h>
  #include <OpenGL/glu.h>
#elif defined(_WIN32)
  #include <windows.h>
  #include <GL/glut.h>
#else
  #include <GL/glut.h>        // Linux
#endif
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <string>

// ─── Window ────────────────────────────────────────────────
const int WIN_W = 900;
const int WIN_H = 600;

// ─── State ─────────────────────────────────────────────────
float  gTime       = 0.0f;   // global animation clock (degrees / frames)
float  gSpeed      = 1.0f;   // animation speed multiplier
bool   gRain       = false;
bool   gNight      = false;

// Mowgli position  (walks left→right, wraps)
float  mowgliX     = -120.0f;
float  mowgliY     = -160.0f;  // ground level

// Baloo position   (behind Mowgli)
float  balooX      = -220.0f;
float  balooY      = -155.0f;

// Bird positions
struct Bird { float x, y, phase; };
std::vector<Bird> birds;

// Firefly positions (night only)
struct Fly { float x, y, blink; };
std::vector<Fly> flies;

// Rain drops (DDA segments)
struct Drop { float x, y; };
std::vector<Drop> drops;

// ════════════════════════════════════════════════════════════
//  GRAPHICS ALGORITHMS
// ════════════════════════════════════════════════════════════

/* ── DDA Line ─────────────────────────────────────────────── */
void ddaLine(float x1, float y1, float x2, float y2)
{
    float dx = x2 - x1, dy = y2 - y1;
    int   steps = (int)(fabs(dx) > fabs(dy) ? fabs(dx) : fabs(dy));
    if (steps == 0) { glVertex2f(x1, y1); return; }
    float xi = dx / steps, yi = dy / steps;
    float x = x1, y = y1;
    glBegin(GL_POINTS);
    for (int i = 0; i <= steps; ++i) {
        glVertex2f(x, y);
        x += xi; y += yi;
    }
    glEnd();
}

/* ── Bresenham Line ───────────────────────────────────────── */
void bresenhamLine(int x1, int y1, int x2, int y2)
{
    int dx = abs(x2 - x1), dy = abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;
    glBegin(GL_POINTS);
    while (true) {
        glVertex2i(x1, y1);
        if (x1 == x2 && y1 == y2) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x1 += sx; }
        if (e2 <  dx) { err += dx; y1 += sy; }
    }
    glEnd();
}

/* ── Midpoint Circle ──────────────────────────────────────── */
void midpointCircle(int cx, int cy, int r, bool fill = false)
{
    if (fill) {
        // filled via horizontal scan lines
        for (int dy = -r; dy <= r; ++dy) {
            int dx = (int)sqrt((double)(r*r - dy*dy));
            glBegin(GL_LINES);
            glVertex2i(cx - dx, cy + dy);
            glVertex2i(cx + dx, cy + dy);
            glEnd();
        }
        return;
    }
    int x = 0, y = r, p = 1 - r;
    glBegin(GL_POINTS);
    while (x <= y) {
        glVertex2i(cx+x, cy+y); glVertex2i(cx-x, cy+y);
        glVertex2i(cx+x, cy-y); glVertex2i(cx-x, cy-y);
        glVertex2i(cx+y, cy+x); glVertex2i(cx-y, cy+x);
        glVertex2i(cx+y, cy-x); glVertex2i(cx-y, cy-x);
        if (p < 0) p += 2*x + 3;
        else { p += 2*(x-y) + 5; --y; }
        ++x;
    }
    glEnd();
}

// ════════════════════════════════════════════════════════════
//  2D TRANSFORMATION HELPERS
// ════════════════════════════════════════════════════════════

void applyTranslation(float tx, float ty)
{ glTranslatef(tx, ty, 0.0f); }

void applyRotation(float angle)
{ glRotatef(angle, 0.0f, 0.0f, 1.0f); }

void applyScaling(float sx, float sy)
{ glScalef(sx, sy, 1.0f); }

// Reflection about Y-axis
void applyReflectionY()
{ glScalef(-1.0f, 1.0f, 1.0f); }

// Reflection about X-axis
void applyReflectionX()
{ glScalef(1.0f, -1.0f, 1.0f); }

// Shear in X direction
void applyShearX(float shx)
{
    float m[16] = {
        1,0,0,0,  shx,1,0,0,  0,0,1,0,  0,0,0,1
    };
    glMultMatrixf(m);
}

// ════════════════════════════════════════════════════════════
//  DRAWING HELPERS  (primitives)
// ════════════════════════════════════════════════════════════

void drawCircleFilled(float cx, float cy, float r, float cr, float cg, float cb)
{
    glColor3f(cr, cg, cb);
    midpointCircle((int)cx, (int)cy, (int)r, true);
}

void drawCircleOutline(float cx, float cy, float r, float cr, float cg, float cb)
{
    glColor3f(cr, cg, cb);
    midpointCircle((int)cx, (int)cy, (int)r, false);
}

void solidPolygon(const float pts[], int n, float cr, float cg, float cb)
{
    glColor3f(cr, cg, cb);
    glBegin(GL_POLYGON);
    for (int i = 0; i < n; i += 2)
        glVertex2f(pts[i], pts[i+1]);
    glEnd();
}

// ════════════════════════════════════════════════════════════
//  SCENE ELEMENTS
// ════════════════════════════════════════════════════════════

/* ── Sky ─────────────────────────────────────────────────── */
void drawSky()
{
    if (gNight) {
        // deep indigo night sky
        glColor3f(0.04f, 0.05f, 0.18f);
    } else {
        // day gradient (approximated with two quads)
        glBegin(GL_QUADS);
        glColor3f(0.25f, 0.55f, 0.95f);  // horizon
        glVertex2f(-450, -10);
        glVertex2f( 450, -10);
        glColor3f(0.05f, 0.25f, 0.75f);  // zenith
        glVertex2f( 450, 300);
        glVertex2f(-450, 300);
        glEnd();
        return;
    }
    glBegin(GL_QUADS);
    glColor3f(0.04f, 0.05f, 0.18f);
    glVertex2f(-450, -10);  glVertex2f(450, -10);
    glVertex2f( 450, 300);  glVertex2f(-450, 300);
    glEnd();
}

/* ── Sun / Moon ──────────────────────────────────────────── */
void drawCelestialBody()
{
    // Sun travels: rises at left, sets at right  (TRANSLATION)
    float angle   = gTime * 0.3f;           // 0..360 cycles slowly
    float radians = angle * 3.14159f / 180.0f;
    float sunX    = 380.0f * cosf(radians);
    float sunY    = 200.0f * sinf(radians) + 100.0f;

    if (!gNight) {
        // Sun – yellow circle (Midpoint Circle algo)
        glPushMatrix();
        applyTranslation(sunX, sunY);
        drawCircleFilled(0, 0, 38, 1.0f, 0.92f, 0.2f);   // face
        // Sun rays (Bresenham lines)
        glColor3f(1.0f, 0.85f, 0.1f);
        for (int i = 0; i < 12; ++i) {
            float a = i * 30.0f * 3.14159f / 180.0f;
            int x2 = (int)(50 * cosf(a));
            int y2 = (int)(50 * sinf(a));
            int x1 = (int)(40 * cosf(a));
            int y1 = (int)(40 * sinf(a));
            bresenhamLine(x1, y1, x2, y2);
        }
        // Simple smiley face on sun
        glColor3f(0.6f, 0.4f, 0.0f);
        bresenhamLine(-10, 8, -6, 12);   // left eye
        bresenhamLine(6, 12, 10, 8);     // right eye
        bresenhamLine(-8, 0, 0, -6);     // smile left
        bresenhamLine(0, -6, 8, 0);      // smile right
        glPopMatrix();
    } else {
        // Moon (crescent via two overlapping circles)
        glPushMatrix();
        applyTranslation(200.0f, 200.0f);
        glColor3f(0.95f, 0.95f, 0.78f);
        midpointCircle(0, 0, 32, true);
        glColor3f(0.04f, 0.05f, 0.18f); // mask
        midpointCircle(14, 8, 26, true);
        glPopMatrix();

        // Stars (points)
        srand(42);
        glColor3f(1.0f, 1.0f, 0.9f);
        glPointSize(2.0f);
        glBegin(GL_POINTS);
        for (int i = 0; i < 60; ++i) {
            float sx = (float)(rand() % 900) - 450.0f;
            float sy = (float)(rand() % 260) + 30.0f;
            glVertex2f(sx, sy);
        }
        glEnd();
        glPointSize(1.0f);
    }
}

/* ── Clouds ──────────────────────────────────────────────── */
void drawCloud(float cx, float cy)
{
    if (gNight) return;
    glColor3f(1.0f, 1.0f, 1.0f);
    midpointCircle((int)cx,      (int)cy,      22, true);
    midpointCircle((int)cx+28,   (int)cy,      18, true);
    midpointCircle((int)cx-28,   (int)cy,      16, true);
    midpointCircle((int)cx+14,   (int)cy+14,   20, true);
    midpointCircle((int)cx-10,   (int)cy+12,   16, true);
}

/* ── Background Mountains ────────────────────────────────── */
void drawMountains()
{
    // dark green rolling hills behind
    float m1[] = {-450,-170, -300,60,  -150,-170};
    float m2[] = {-200,-170, 0,90,     200,-170};
    float m3[] = {100,-170,  320,50,   450,-170};
    if (gNight) {
        solidPolygon(m1,6, 0.04f,0.12f,0.04f);
        solidPolygon(m2,6, 0.05f,0.14f,0.05f);
        solidPolygon(m3,6, 0.03f,0.10f,0.03f);
    } else {
        solidPolygon(m1,6, 0.10f,0.38f,0.10f);
        solidPolygon(m2,6, 0.12f,0.42f,0.12f);
        solidPolygon(m3,6, 0.08f,0.35f,0.08f);
    }
}

/* ── Ground ──────────────────────────────────────────────── */
void drawGround()
{
    // ground strip
    if (gNight)
        glColor3f(0.05f, 0.15f, 0.05f);
    else
        glColor3f(0.12f, 0.45f, 0.12f);

    glBegin(GL_QUADS);
    glVertex2f(-450,-170);
    glVertex2f( 450,-170);
    glVertex2f( 450,-300);
    glVertex2f(-450,-300);
    glEnd();

    // ground line (Bresenham)
    if (gNight) glColor3f(0.08f, 0.25f, 0.08f);
    else        glColor3f(0.08f, 0.35f, 0.08f);
    bresenhamLine(-450,-170, 450,-170);
}

/* ── Grass Blades (Shear Transform) ─────────────────────── */
void drawGrass()
{
    float shearAmt = 0.3f * sinf(gTime * 0.05f);   // wind sway
    if (gNight) glColor3f(0.05f, 0.22f, 0.05f);
    else        glColor3f(0.15f, 0.55f, 0.15f);

    for (int gx = -440; gx < 440; gx += 8) {
        glPushMatrix();
        applyTranslation((float)gx, -170.0f);
        applyShearX(shearAmt);          // SHEAR
        // grass blade as thin triangle (polygon)
        float blade[] = {-2,0, 2,0, 0,18};
        glBegin(GL_TRIANGLES);
        glVertex2f(blade[0],blade[1]);
        glVertex2f(blade[2],blade[3]);
        glVertex2f(blade[4],blade[5]);
        glEnd();
        glPopMatrix();
    }
}

/* ── Water / River (with Reflection) ────────────────────── */
void drawRiver()
{
    // River bank
    if (gNight) glColor3f(0.04f,0.08f,0.20f);
    else        glColor3f(0.15f,0.45f,0.80f);
    glBegin(GL_QUADS);
    glVertex2f(-450,-240);
    glVertex2f(-150,-240);
    glVertex2f(-150,-170);
    glVertex2f(-450,-170);
    glEnd();

    // Ripple lines (DDA – horizontal wavy)
    glColor3f(0.5f, 0.75f, 1.0f);
    float waveOff = 5.0f * sinf(gTime * 0.1f);
    for (int ry = -180; ry > -240; ry -= 12) {
        ddaLine(-440, ry + waveOff, -160, ry - waveOff);
    }

    // ── REFLECTION of right-side tree in water (Reflection transform) ──
    glPushMatrix();
    applyTranslation(-300.0f, -170.0f);
    applyReflectionX();                 // REFLECTION about X
    applyScaling(0.6f, 0.6f);          // slightly smaller
    if (gNight) glColor3f(0.04f,0.15f,0.04f);
    else        glColor3f(0.08f,0.30f,0.08f);
    // reflected trunk
    glBegin(GL_QUADS);
    glVertex2f(-8,0); glVertex2f(8,0); glVertex2f(8,80); glVertex2f(-8,80);
    glEnd();
    // reflected canopy blob
    midpointCircle(0, 80, 36, true);
    glPopMatrix();
}

/* ── Tree ────────────────────────────────────────────────── */
void drawTree(float x, float y, float scaleFactor, bool big)
{
    glPushMatrix();
    applyTranslation(x, y);
    applyScaling(scaleFactor, scaleFactor);   // SCALING

    int trunkH = big ? 110 : 70;
    int trunkW = big ? 10  : 7;

    // Trunk (Bresenham)
    if (gNight) glColor3f(0.15f, 0.08f, 0.02f);
    else        glColor3f(0.30f, 0.18f, 0.05f);
    for (int tx = -trunkW; tx <= trunkW; ++tx)
        bresenhamLine(tx, 0, tx, trunkH);

    // Canopy layers (Midpoint circles + polygon leaf tufts)
    float cr = gNight ? 0.04f : 0.08f;
    float cg = gNight ? 0.22f : 0.50f;
    float cb = gNight ? 0.04f : 0.08f;

    int r1 = big ? 52 : 36;
    int r2 = big ? 44 : 30;
    int r3 = big ? 36 : 24;

    drawCircleFilled(0, trunkH,    r1, cr, cg, cb);
    drawCircleFilled(-r1*0.45f, trunkH+r1*0.3f, r2,
                     cr+0.02f, cg+0.06f, cb+0.02f);
    drawCircleFilled( r1*0.45f, trunkH+r1*0.3f, r3,
                     cr+0.01f, cg+0.04f, cb+0.01f);

    // Vine (DDA line hanging down)
    glColor3f(0.15f, 0.45f, 0.10f);
    ddaLine(-5, trunkH+10, -25, trunkH-20);
    ddaLine( 5, trunkH+20,  20, trunkH-10);

    glPopMatrix();
}

/* ── Spinning Flower (Rotation) ─────────────────────────── */
void drawFlower(float x, float y)
{
    glPushMatrix();
    applyTranslation(x, y);
    applyRotation(gTime * 2.0f);          // ROTATION

    // 6 petals
    for (int p = 0; p < 6; ++p) {
        glPushMatrix();
        applyRotation(p * 60.0f);
        glColor3f(1.0f, 0.5f, 0.8f);
        midpointCircle(0, 12, 7, true);
        glPopMatrix();
    }
    // Centre
    glColor3f(1.0f, 0.9f, 0.1f);
    midpointCircle(0, 0, 6, true);

    glPopMatrix();
}

/* ── Bird (TRANSLATION animated) ────────────────────────── */
void drawBird(float x, float y, float wingPhase)
{
    glPushMatrix();
    applyTranslation(x, y);

    float wf = sinf(wingPhase) * 10.0f;  // wing flap amount

    glColor3f(0.15f, 0.12f, 0.08f);
    // body
    midpointCircle(0, 0, 6, true);
    // left wing (Bresenham)
    bresenhamLine(0, 2, -18, (int)(2 + wf));
    bresenhamLine(-18,(int)(2+wf), -8, 4);
    // right wing
    bresenhamLine(0, 2,  18, (int)(2 + wf));
    bresenhamLine( 18,(int)(2+wf),  8, 4);
    // beak
    bresenhamLine(6, 0, 12, -2);

    glPopMatrix();
}

/* ── Mowgli (stick figure boy, TRANSLATION animated) ─── */
void drawMowgli(float x, float y)
{
    float legSwing = sinf(gTime * 0.3f) * 15.0f;

    glPushMatrix();
    applyTranslation(x, y);

    // Head (Midpoint Circle)
    glColor3f(0.75f, 0.52f, 0.28f);
    midpointCircle(0, 38, 12, true);

    // Hair tuft (polygon)
    glColor3f(0.15f, 0.10f, 0.05f);
    float hair[] = {-6,48, 0,56, 6,48};
    solidPolygon(hair, 3, 0.15f,0.10f,0.05f);

    // Eyes (points)
    glColor3f(0.0f,0.0f,0.0f);
    glPointSize(3.0f);
    glBegin(GL_POINTS);
    glVertex2f(-4, 40); glVertex2f(4, 40);
    glEnd();
    glPointSize(1.0f);

    // Smile (Bresenham)
    glColor3f(0.6f, 0.2f, 0.1f);
    bresenhamLine(-4,33, 0,30);
    bresenhamLine( 0,30,  4,33);

    // Body (loincloth – polygon)
    glColor3f(0.55f, 0.30f, 0.10f);
    glBegin(GL_QUADS);
    glVertex2f(-7,26); glVertex2f(7,26); glVertex2f(7,10); glVertex2f(-7,10);
    glEnd();

    // Bresenham torso line
    glColor3f(0.60f, 0.35f, 0.15f);
    bresenhamLine(0, 26, 0, 10);

    // Arms (Bresenham)
    float armSwing = cosf(gTime * 0.3f) * 12.0f;
    glColor3f(0.75f, 0.52f, 0.28f);
    bresenhamLine(0,22, (int)(-14), (int)(14 + armSwing));
    bresenhamLine(0,22, (int)( 14), (int)(14 - armSwing));

    // Legs (Bresenham with swing)
    glColor3f(0.75f, 0.52f, 0.28f);
    bresenhamLine(0,10, (int)(-8 + legSwing*0.5f), (int)(-14 + legSwing));
    bresenhamLine(0,10, (int)( 8 - legSwing*0.5f), (int)(-14 - legSwing));

    glPopMatrix();
}

/* ── Baloo the Bear (TRANSLATION animated) ───────────────── */
void drawBaloo(float x, float y)
{
    float waddle = sinf(gTime * 0.25f) * 5.0f;

    glPushMatrix();
    applyTranslation(x, y + waddle);

    // Body (big filled circle)
    glColor3f(0.45f, 0.32f, 0.20f);
    midpointCircle(0, 20, 30, true);

    // Belly highlight
    glColor3f(0.70f, 0.55f, 0.38f);
    midpointCircle(0, 16, 18, true);

    // Head
    glColor3f(0.45f, 0.32f, 0.20f);
    midpointCircle(0, 52, 22, true);

    // Ears (circles, Midpoint)
    midpointCircle(-18, 68, 10, true);
    midpointCircle( 18, 68, 10, true);
    glColor3f(0.60f, 0.40f, 0.28f);
    midpointCircle(-18, 68, 6, true);
    midpointCircle( 18, 68, 6, true);

    // Muzzle
    glColor3f(0.70f, 0.55f, 0.40f);
    midpointCircle(0, 48, 10, true);

    // Eyes (points)
    glColor3f(0.05f,0.05f,0.05f);
    glPointSize(4.0f);
    glBegin(GL_POINTS);
    glVertex2f(-7.0f, 56.0f); glVertex2f(7.0f, 56.0f);
    glEnd();
    glPointSize(1.0f);

    // Nose (small filled circle – Midpoint)
    glColor3f(0.1f,0.1f,0.1f);
    midpointCircle(0, 48, 4, true);

    // Arms (Bresenham)
    float armSw = cosf(gTime * 0.25f) * 10.0f;
    glColor3f(0.45f, 0.32f, 0.20f);
    bresenhamLine(-26,30, (int)(-46), (int)(8  + armSw));
    bresenhamLine( 26,30, (int)( 46), (int)(8  - armSw));

    // Legs
    float legSw = sinf(gTime * 0.25f) * 10.0f;
    bresenhamLine(-14,0, (int)(-20), (int)(-28 + legSw));
    bresenhamLine( 14,0, (int)( 20), (int)(-28 - legSw));

    glPopMatrix();
}

/* ── Fireflies (night only) ──────────────────────────────── */
void drawFireflies()
{
    if (!gNight) return;
    for (auto& f : flies) {
        float brightness = 0.5f + 0.5f * sinf(gTime * 0.4f + f.blink);
        glColor3f(brightness, brightness * 0.9f, 0.0f);
        glPointSize(3.0f);
        glBegin(GL_POINTS);
        glVertex2f(f.x, f.y);
        glEnd();
        // DDA glow halo
        glColor3f(brightness*0.3f, brightness*0.3f, 0.0f);
        ddaLine(f.x-4, f.y, f.x+4, f.y);
        ddaLine(f.x, f.y-4, f.x, f.y+4);
    }
    glPointSize(1.0f);
}

/* ── Rain (DDA streaks) ──────────────────────────────────── */
void drawRain()
{
    if (!gRain) return;
    glColor3f(0.5f, 0.6f, 0.9f);
    for (auto& d : drops) {
        ddaLine(d.x, d.y, d.x + 3, d.y - 18);
    }
}

/* ── Jungle Title Label ──────────────────────────────────── */
void drawText(float x, float y, const std::string& s, float r, float g, float b)
{
    glColor3f(r, g, b);
    glRasterPos2f(x, y);
    for (char c : s)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
}

// ════════════════════════════════════════════════════════════
//  MAIN DISPLAY CALLBACK
// ════════════════════════════════════════════════════════════
void display()
{
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();

    // ── Background ──────────────────────────────────────────
    drawSky();
    drawCelestialBody();
    drawMountains();

    // ── Clouds (translate slowly) ────────────────────────────
    float cloudOff = fmod(gTime * 0.4f, 600.0f) - 300.0f;
    drawCloud( cloudOff - 200.0f, 220.0f);
    drawCloud( cloudOff + 100.0f, 185.0f);
    drawCloud( cloudOff + 350.0f, 230.0f);

    // ── River & reflection ───────────────────────────────────
    drawRiver();

    // ── Ground ──────────────────────────────────────────────
    drawGround();

    // ── Trees (various scales and positions) ─────────────────
    float treePulse = 1.0f + 0.02f * sinf(gTime * 0.08f);  // gentle scale pulse
    drawTree(-380.0f, -170.0f, 1.1f * treePulse, true);
    drawTree(-260.0f, -170.0f, 0.85f * treePulse, false);
    drawTree( 160.0f, -170.0f, 1.2f * treePulse, true);
    drawTree( 290.0f, -170.0f, 0.90f * treePulse, false);
    drawTree( 390.0f, -170.0f, 0.75f * treePulse, false);

    // ── Grass (shear) ────────────────────────────────────────
    drawGrass();

    // ── Flowers ──────────────────────────────────────────────
    drawFlower(-340.0f, -160.0f);
    drawFlower( 260.0f, -160.0f);
    drawFlower( 350.0f, -162.0f);
    drawFlower( -80.0f, -158.0f);

    // ── Rain ─────────────────────────────────────────────────
    drawRain();

    // ── Birds ────────────────────────────────────────────────
    for (auto& b : birds)
        drawBird(b.x, b.y, b.phase + gTime * 0.3f);

    // ── Baloo ────────────────────────────────────────────────
    drawBaloo(balooX, balooY);

    // ── Mowgli ───────────────────────────────────────────────
    drawMowgli(mowgliX, mowgliY);

    // ── Fireflies ────────────────────────────────────────────
    drawFireflies();

    glutSwapBuffers();
}

// ════════════════════════════════════════════════════════════
//  UPDATE / ANIMATION
// ════════════════════════════════════════════════════════════
void update(int)
{
    gTime += gSpeed;

    // ── Mowgli walks (TRANSLATION) ───────────────────────────
    mowgliX += 0.8f * gSpeed;
    if (mowgliX > 480.0f) mowgliX = -480.0f;

    // ── Baloo follows (TRANSLATION) ──────────────────────────
    balooX += 0.6f * gSpeed;
    if (balooX > 400.0f) balooX = -560.0f;

    // ── Birds fly (TRANSLATION) ──────────────────────────────
    for (auto& b : birds) {
        b.x += (1.2f + b.phase * 0.1f) * gSpeed;
        if (b.x > 500.0f) b.x = -500.0f;
    }

    // ── Rain drops update ────────────────────────────────────
    if (gRain) {
        for (auto& d : drops) {
            d.y -= 6.0f * gSpeed;
            d.x += 1.5f * gSpeed;
            if (d.y < -300.0f) {
                d.y = 300.0f;
                d.x = (float)(rand() % 900) - 450.0f;
            }
        }
    }

    glutPostRedisplay();
    glutTimerFunc(16, update, 0);  // ~60 FPS
}

// ════════════════════════════════════════════════════════════
//  KEYBOARD
// ════════════════════════════════════════════════════════════
void keyboard(unsigned char key, int, int)
{
    switch (key) {
        case 27:  exit(0); break;
        case 'r': case 'R': gRain  = !gRain;  break;
        case 'n': case 'N': gNight = !gNight; break;
        case '+': gSpeed = (gSpeed < 4.0f) ? gSpeed + 0.5f : gSpeed; break;
        case '-': gSpeed = (gSpeed > 0.5f) ? gSpeed - 0.5f : gSpeed; break;
    }
    glutPostRedisplay();
}

// ════════════════════════════════════════════════════════════
//  INITIALISE SCENE DATA
// ════════════════════════════════════════════════════════════
void initScene()
{
    srand((unsigned)time(nullptr));

    // Birds
    birds.push_back({-300.0f, 160.0f, 0.0f});
    birds.push_back({-100.0f, 190.0f, 1.2f});
    birds.push_back({ 80.0f,  145.0f, 2.5f});
    birds.push_back({ 250.0f, 175.0f, 0.8f});

    // Fireflies
    for (int i = 0; i < 20; ++i) {
        Fly f;
        f.x = (float)(rand() % 600) - 300.0f;
        f.y = (float)(rand() % 130) - 170.0f;
        f.blink = (float)(rand() % 628) / 100.0f;
        flies.push_back(f);
    }

    // Rain drops
    for (int i = 0; i < 150; ++i) {
        Drop d;
        d.x = (float)(rand() % 900) - 450.0f;
        d.y = (float)(rand() % 600) - 300.0f;
        drops.push_back(d);
    }
}

// ════════════════════════════════════════════════════════════
//  MAIN
// ════════════════════════════════════════════════════════════
int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WIN_W, WIN_H);
    glutInitWindowPosition(100, 80);
    glutCreateWindow("The Jungle Book — 2D Computer Graphics Project");

    // Coordinate system: centre at window middle
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-WIN_W/2, WIN_W/2, -WIN_H/2, WIN_H/2);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glClearColor(0.05f, 0.25f, 0.75f, 1.0f);
    glPointSize(1.0f);

    initScene();

    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(16, update, 0);

    glutMainLoop();
    return 0;
}
