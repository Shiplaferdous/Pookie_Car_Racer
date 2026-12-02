#include <GL/glut.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <vector>

// ==========================================
// 1. WINDOW & PERSPECTIVE ROAD CONSTANTS
// ==========================================
const int WIN_W = 640;
const int WIN_H = 820;

float getRoadScale(float y) {
    float t = std::max(0.0f, std::min(1.0f, y / WIN_H));
    return 1.25f - 0.68f * t;
}

float getRoadHalfW(float y) { return 185.0f * getRoadScale(y); }

float getLaneX(int lane, float y) {
    float halfW = getRoadHalfW(y);
    return (WIN_W * 0.5f) + ((lane - 1) * (halfW * 2.0f / 3.0f));
}

// ==========================================
// 2. PLAYER CAR & GAME STATE
// ==========================================
int currentLane = 1; // 0 = left, 1 = middle, 2 = right
float playerX = WIN_W * 0.5f;
float playerY = 140.0f;

const float PLAYER_W = 70.0f;
const float PLAYER_H = 122.0f;

float speedBoost = 0.0f; // Starts after 15 coins: +0.1 per extra coin (16->0.1, 17->0.2...)
bool isStopped = false;  // Spacebar stop/resume toggle

int lives = 3;
int score = 0;
bool gameOver = false;
bool hitBlackCoin = false;
float missFlashTimer = 0.0f;
float boostFlashTimer = 0.0f;
int prevElapsedMs = 0;

float roadScroll = 0.0f;
float animTime = 0.0f;
float blackCoinTimer = 1.6f;

struct Coin {
    int lane;
    float y;
    float radius;
    float speed;
    bool isBlack;
};

std::vector<Coin> coins;
float spawnTimer = 0.0f;

// ==========================================
// 3. DRAWING HELPERS
// ==========================================
void drawRect(float cx, float cy, float w, float h, float r, float g, float b) {
    glColor3f(r, g, b);
    glBegin(GL_QUADS);
        glVertex2f(cx - w * 0.5f, cy - h * 0.5f);
        glVertex2f(cx + w * 0.5f, cy - h * 0.5f);
        glVertex2f(cx + w * 0.5f, cy + h * 0.5f);
        glVertex2f(cx - w * 0.5f, cy + h * 0.5f);
    glEnd();
}

void drawEllipse(float cx, float cy, float rx, float ry, float r, float g, float b, int segs = 24) {
    glColor3f(r, g, b);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(cx, cy);
        for (int i = 0; i <= segs; ++i) {
            float ang = (2.0f * 3.14159265f * i) / segs;
            glVertex2f(cx + std::cos(ang) * rx, cy + std::sin(ang) * ry);
        }
    glEnd();
}

void drawText(float x, float y, const char* text, void* font = GLUT_BITMAP_HELVETICA_18,
              float r = 1.0f, float g = 1.0f, float b = 1.0f) {
    glColor3f(r, g, b);
    glRasterPos2f(x, y);
    for (const char* c = text; *c != '\0'; ++c) glutBitmapCharacter(font, *c);
}

// ==========================================
// 4. POOKIE BOW & BIGGER REALISTIC PINK CAR
// ==========================================
void drawPookieBow(float bx, float by, float s) {
    glColor3f(0.72f, 0.09f, 0.36f);
    glBegin(GL_TRIANGLES);
        glVertex2f(bx - 3.2f * s, by - 2.0f * s); glVertex2f(bx - 15.0f * s, by - 19.0f * s); glVertex2f(bx - 5.0f * s, by - 20.0f * s);
        glVertex2f(bx + 3.2f * s, by - 2.0f * s); glVertex2f(bx + 15.0f * s, by - 19.0f * s); glVertex2f(bx + 5.0f * s, by - 20.0f * s);
    glEnd();

    drawEllipse(bx - 13.5f * s, by + 1.5f * s, 12.5f * s, 8.2f * s, 0.96f, 0.17f, 0.53f);
    drawEllipse(bx + 13.5f * s, by + 1.5f * s, 12.5f * s, 8.2f * s, 0.96f, 0.17f, 0.53f);
    drawEllipse(bx - 13.5f * s, by + 3.0f * s, 7.8f * s, 4.5f * s, 1.0f, 0.58f, 0.79f);
    drawEllipse(bx + 13.5f * s, by + 3.0f * s, 7.8f * s, 4.5f * s, 1.0f, 0.58f, 0.79f);
    drawEllipse(bx, by + 1.5f * s, 6.5f * s, 7.0f * s, 0.80f, 0.07f, 0.36f);
    drawEllipse(bx, by + 2.2f * s, 3.2f * s, 3.5f * s, 1.0f, 0.62f, 0.82f, 12);
}

void drawPlayerCar() {
    float s = getRoadScale(playerY);
    float x = playerX, y = playerY, w = PLAYER_W * s, h = PLAYER_H * s;
    drawEllipse(x + 4.5f * s, y - 3.5f * s, w * 0.60f, h * 0.54f, 0.42f, 0.30f, 0.18f);

    float wx[2] = {x - w * 0.5f - 2.5f * s, x + w * 0.5f + 2.5f * s};
    float wy[2] = {y + 32.0f * s, y - 32.0f * s};
    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < 2; ++j) {
            drawEllipse(wx[i], wy[j], 5.2f * s, 13.5f * s, 0.09f, 0.09f, 0.12f, 16);
            drawRect(wx[i] + (i == 0 ? -1.4f : 1.4f) * s, wy[j], 2.2f * s, 13.0f * s, 0.68f, 0.70f, 0.74f);
        }
    }

    drawEllipse(x - w * 0.55f, y + 12.0f * s, 6.0f * s, 3.8f * s, 0.88f, 0.30f, 0.58f, 14);
    drawEllipse(x + w * 0.55f, y + 12.0f * s, 6.0f * s, 3.8f * s, 0.88f, 0.30f, 0.58f, 14);
    drawEllipse(x, y + 31.0f * s, w * 0.49f, 23.0f * s, 0.99f, 0.54f, 0.75f);
    drawEllipse(x, y - 31.0f * s, w * 0.49f, 23.0f * s, 0.92f, 0.42f, 0.65f);
    drawRect(x, y, w * 0.96f, h * 0.56f, 1.0f, 0.56f, 0.77f);
    drawRect(x - w * 0.46f, y, 3.2f * s, h * 0.52f, 0.86f, 0.28f, 0.54f);
    drawRect(x + w * 0.46f, y, 3.2f * s, h * 0.52f, 0.86f, 0.28f, 0.54f);

    drawRect(x - 16.5f * s, y + 31.0f * s, 1.8f * s, 24.0f * s, 0.88f, 0.34f, 0.60f);
    drawRect(x + 16.5f * s, y + 31.0f * s, 1.8f * s, 24.0f * s, 0.88f, 0.34f, 0.60f);
    drawRect(x, y + 8.5f * s,  w * 0.72f, 17.0f * s, 0.18f, 0.26f, 0.36f);
    drawRect(x - 9.0f * s, y + 9.5f * s, 13.0f * s, 12.0f * s, 0.52f, 0.74f, 0.88f);
    drawRect(x, y - 7.5f * s,  w * 0.68f, 21.0f * s, 0.98f, 0.45f, 0.69f);
    drawRect(x, y - 23.0f * s, w * 0.65f, 12.0f * s, 0.16f, 0.23f, 0.32f);

    drawEllipse(x - 21.5f * s, y + 2.0f * s, 5.2f * s, 3.4f * s, 1.0f, 0.30f, 0.56f);
    drawEllipse(x + 21.5f * s, y + 2.0f * s, 5.2f * s, 3.4f * s, 1.0f, 0.30f, 0.56f);
    drawEllipse(x - 18.5f * s, y + 48.0f * s, 6.2f * s, 3.6f * s, 1.0f, 0.98f, 0.72f);
    drawEllipse(x + 18.5f * s, y + 48.0f * s, 6.2f * s, 3.6f * s, 1.0f, 0.98f, 0.72f);
    drawRect(x - 18.5f * s, y - 49.0f * s, 12.0f * s, 4.2f * s, 0.96f, 0.14f, 0.20f);
    drawRect(x + 18.5f * s, y - 49.0f * s, 12.0f * s, 4.2f * s, 0.96f, 0.14f, 0.20f);
    drawPookieBow(x, y + 31.0f * s, s);
}

// ==========================================
// 5. COINS, TAPERING MUD ROAD & TREES
// ==========================================
void drawCoin(const Coin& c) {
    float s = getRoadScale(c.y);
    float cx = getLaneX(c.lane, c.y);
    float spin = 0.82f + 0.18f * std::fabs(std::cos(animTime * 4.5f + c.y * 0.02f));
    float rx = c.radius * s * spin, ry = c.radius * s;
    drawEllipse(cx + 3.0f * s, c.y - 4.0f * s, rx * 0.95f, ry * 0.90f, 0.46f, 0.34f, 0.21f, 18);

    if (c.isBlack) {
        drawEllipse(cx, c.y, rx + 3.0f * s, ry + 3.0f * s, 0.92f, 0.16f, 0.20f, 22);
        drawEllipse(cx, c.y, rx, ry, 0.07f, 0.07f, 0.09f, 22);
        drawEllipse(cx, c.y, rx * 0.72f, ry * 0.72f, 0.18f, 0.18f, 0.22f, 20);
        glColor3f(1.0f, 0.26f, 0.26f); glLineWidth(2.8f);
        glBegin(GL_LINES);
            glVertex2f(cx - rx * 0.36f, c.y - ry * 0.36f); glVertex2f(cx + rx * 0.36f, c.y + ry * 0.36f);
            glVertex2f(cx - rx * 0.36f, c.y + ry * 0.36f); glVertex2f(cx + rx * 0.36f, c.y - ry * 0.36f);
        glEnd();
    } else {
        drawEllipse(cx, c.y, rx, ry, 0.82f, 0.56f, 0.06f, 20);
        drawEllipse(cx, c.y, rx * 0.82f, ry * 0.82f, 1.0f, 0.84f, 0.16f, 20);
        drawEllipse(cx - rx * 0.24f, c.y + ry * 0.24f, rx * 0.25f, ry * 0.25f, 1.0f, 0.98f, 0.76f, 12);
        drawRect(cx, c.y, std::max(2.0f, rx * 0.20f), ry * 0.72f, 0.82f, 0.54f, 0.05f);
    }
}

void drawBigTree(float tx, float ty, float s) {
    drawEllipse(tx + 8.0f * s, ty - 38.0f * s, 44.0f * s, 16.0f * s, 0.24f, 0.50f, 0.24f, 18);
    drawRect(tx, ty - 20.0f * s, 20.0f * s, 48.0f * s, 0.36f, 0.21f, 0.10f);
    drawEllipse(tx, ty + 18.0f * s, 52.0f * s, 44.0f * s, 0.10f, 0.40f, 0.16f, 22);
    drawEllipse(tx - 24.0f * s, ty + 10.0f * s, 34.0f * s, 30.0f * s, 0.15f, 0.49f, 0.20f, 20);
    drawEllipse(tx + 24.0f * s, ty + 10.0f * s, 34.0f * s, 30.0f * s, 0.15f, 0.49f, 0.20f, 20);
    drawEllipse(tx, ty + 32.0f * s, 38.0f * s, 30.0f * s, 0.20f, 0.59f, 0.25f, 20);
}

void drawRoadAndTrees() {
    drawRect(WIN_W * 0.5f, WIN_H * 0.5f, WIN_W, WIN_H, 0.35f, 0.63f, 0.27f);

    float step = 10.0f;
    for (float y = 0.0f; y <= WIN_H; y += step) {
        float hw = getRoadHalfW(y), s = getRoadScale(y), cx = WIN_W * 0.5f;
        drawRect(cx, y, hw * 2.0f, step + 2.0f, 0.70f, 0.56f, 0.38f);
        for (int l = 0; l < 3; ++l) {
            drawRect(getLaneX(l, y), y, 36.0f * s, step + 2.0f, 0.78f, 0.65f, 0.46f);
        }
        drawRect(cx - hw * 0.82f, y, 2.5f * s, step + 2.0f, 0.34f, 0.23f, 0.14f);
        drawRect(cx + hw * 0.82f, y, 2.5f * s, step + 2.0f, 0.34f, 0.23f, 0.14f);
    }

    float treeSpacing = 190.0f, tOff = std::fmod(roadScroll, treeSpacing);
    for (float baseY = -120.0f; baseY < WIN_H + 220.0f; baseY += treeSpacing) {
        float yL = baseY - tOff, sL = getRoadScale(yL), hwL = getRoadHalfW(yL);
        drawBigTree(std::max(35.0f, (WIN_W * 0.5f) - hwL - 62.0f * sL), yL, sL);

        float yR = baseY + 95.0f - tOff, sR = getRoadScale(yR), hwR = getRoadHalfW(yR);
        drawBigTree(std::min(WIN_W - 35.0f, (WIN_W * 0.5f) + hwR + 62.0f * sR), yR, sR);
    }
}

void spawnGoldTriple() {
    int lane = std::rand() % 3;
    for (const auto& other : coins) {
        if (other.lane == lane && other.y > WIN_H - 170.0f) return;
    }
    float spd = 190.0f + (std::rand() % 45) + speedBoost * 35.0f;
    for (int i = 0; i < 3; ++i) {
        coins.push_back({lane, WIN_H + 35.0f + i * 44.0f, 21.0f, spd, false});
    }
}

void spawnSeparateBlackCoin() {
    int lane = std::rand() % 3;
    for (const auto& other : coins) {
        if (other.lane == lane && other.y > WIN_H - 165.0f) return;
    }
    coins.push_back({lane, WIN_H + 45.0f, 29.0f, 185.0f + (std::rand() % 50) + speedBoost * 35.0f, true});
}

// ==========================================
// 6. COLLISION, RESET & UPDATE
// ==========================================
bool checkCoinTouch(const Coin& c) {
    float s = getRoadScale(c.y);
    return std::fabs(playerX - getLaneX(c.lane, c.y)) < (PLAYER_W * 0.44f * s + c.radius * s) &&
           std::fabs(playerY - c.y) < (PLAYER_H * 0.44f * s + c.radius * s);
}

void resetGame() {
    currentLane = 1; speedBoost = 0.0f; isStopped = false; lives = 3; score = 0;
    gameOver = false; hitBlackCoin = false; missFlashTimer = 0.0f; boostFlashTimer = 0.0f;
    roadScroll = 0.0f; spawnTimer = 0.25f; blackCoinTimer = 1.4f;
    coins.clear(); playerX = getLaneX(currentLane, playerY);
}

void update(float dt) {
    if (gameOver) return;
    animTime += dt;
    playerX += (getLaneX(currentLane, playerY) - playerX) * std::min(1.0f, dt * 13.0f);

    if (missFlashTimer > 0.0f) missFlashTimer = std::max(0.0f, missFlashTimer - dt);
    if (boostFlashTimer > 0.0f) boostFlashTimer = std::max(0.0f, boostFlashTimer - dt);
    if (isStopped) return;

    float roadSpeed = 235.0f + speedBoost * 38.0f;
    roadScroll += roadSpeed * dt;

    spawnTimer -= dt;
    if (spawnTimer <= 0.0f) {
        spawnGoldTriple();
        spawnTimer = std::max(0.45f, 1.15f - speedBoost * 0.05f) + ((std::rand() % 20) / 100.0f);
    }

    blackCoinTimer -= dt;
    if (blackCoinTimer <= 0.0f) {
        spawnSeparateBlackCoin();
        blackCoinTimer = std::max(0.85f, 1.55f - speedBoost * 0.06f) + ((std::rand() % 70) / 100.0f);
    }

    for (size_t i = 0; i < coins.size(); ) {
        coins[i].y -= (coins[i].speed + speedBoost * 12.0f) * dt;
        if (checkCoinTouch(coins[i])) {
            if (coins[i].isBlack) { hitBlackCoin = true; gameOver = true; return; }
            score += 1;
            float newBoost = (score > 15) ? ((score - 15) * 0.1f) : 0.0f; // +0.1 per coin after 15
            if (newBoost > speedBoost + 0.001f) { speedBoost = newBoost; boostFlashTimer = 0.7f; }
            coins.erase(coins.begin() + i); continue;
        }
        if (coins[i].y < -40.0f) {
            if (!coins[i].isBlack) {
                lives -= 1; missFlashTimer = 0.8f;
                if (lives <= 0) { lives = 0; gameOver = true; }
            }
            coins.erase(coins.begin() + i);
        } else ++i;
    }
}

// ==========================================
// 7. HUD, RENDER & KEYBOARD
// ==========================================
void drawHUD() {
    char buf[128];
    drawText(16.0f, WIN_H - 28.0f, "Left / ( : Left   |   Right / ) : Right", GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);
    drawText(16.0f, WIN_H - 46.0f, "Space : Stop/Resume   |   R : Restart", GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);
    std::snprintf(buf, sizeof(buf), "Gold Coins: %d   |   Boost: +%.1f   |   Misses Left: %d / 3", score, speedBoost, lives);
    drawText(16.0f, WIN_H - 68.0f, buf, GLUT_BITMAP_HELVETICA_12, 1.0f, 0.90f, 0.35f);

    for (int i = 0; i < 3; ++i) {
        float hx = WIN_W - 35.0f - i * 28.0f;
        drawEllipse(hx, WIN_H - 42.0f, 9.0f, 9.0f,
                    i < lives ? 1.0f : 0.35f, i < lives ? 0.82f : 0.35f, i < lives ? 0.18f : 0.40f);
    }

    if (!gameOver) {
        if (isStopped) drawText(255.0f, WIN_H - 42.0f, "STOPPED (Space)", GLUT_BITMAP_HELVETICA_18, 1.0f, 0.90f, 0.35f);
        else if (boostFlashTimer > 0.0f) {
            std::snprintf(buf, sizeof(buf), "SPEED +0.1 (+%.1f)", speedBoost);
            drawText(240.0f, WIN_H - 42.0f, buf, GLUT_BITMAP_HELVETICA_18, 0.45f, 1.0f, 0.65f);
        }
        else if (missFlashTimer > 0.0f) drawText(245.0f, WIN_H - 42.0f, "GOLD COIN MISSED!", GLUT_BITMAP_HELVETICA_18, 1.0f, 0.35f, 0.35f);
        drawText(125.0f, 20.0f, "After 15 Coins, Each Coin = +0.1 Speed   |   Avoid Black Coins!", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.95f, 0.95f);
    } else {
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0.05f, 0.05f, 0.10f, 0.74f);
        glBegin(GL_QUADS);
            glVertex2f(0.0f, 0.0f); glVertex2f(WIN_W, 0.0f);
            glVertex2f(WIN_W, WIN_H); glVertex2f(0.0f, WIN_H);
        glEnd(); glDisable(GL_BLEND);

        drawText(245.0f, WIN_H * 0.5f + 40.0f, "GAME OVER!", GLUT_BITMAP_TIMES_ROMAN_24, 1.0f, 0.45f, 0.72f);
        drawText(195.0f, WIN_H * 0.5f, hitBlackCoin ? "You touched a BLACK COIN!" : "You missed 3 gold coins.",
                 GLUT_BITMAP_HELVETICA_18, 1.0f, hitBlackCoin ? 0.35f : 1.0f, hitBlackCoin ? 0.35f : 1.0f);
        std::snprintf(buf, sizeof(buf), "Gold Coins Collected: %d", score);
        drawText(215.0f, WIN_H * 0.5f - 35.0f, buf, GLUT_BITMAP_HELVETICA_18, 1.0f, 0.90f, 0.55f);
        drawText(225.0f, WIN_H * 0.5f - 75.0f, "Press 'R' to play again", GLUT_BITMAP_HELVETICA_18, 0.75f, 0.95f, 1.0f);
    }
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    drawRoadAndTrees();
    for (const auto& c : coins) drawCoin(c);
    drawPlayerCar();
    drawHUD();
    glutSwapBuffers();
}

void timerFunc(int value) {
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (now - prevElapsedMs) / 1000.0f;
    prevElapsedMs = now;
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.05f) dt = 0.05f;
    update(dt);
    glutPostRedisplay();
    glutTimerFunc(16, timerFunc, value);
}

void specialKeys(int key, int, int) {
    if (gameOver) return;
    if (key == GLUT_KEY_LEFT && currentLane > 0) currentLane--;
    else if (key == GLUT_KEY_RIGHT && currentLane < 2) currentLane++;
}

void keyboardKeys(unsigned char key, int, int) {
    if (!gameOver) {
        if (key == '(' && currentLane > 0) currentLane--;
        else if (key == ')' && currentLane < 2) currentLane++;
        else if (key == ' ') isStopped = !isStopped;
    }
    if (key == 'r' || key == 'R') resetGame();
    else if (key == 27) std::exit(0);
}

void initGL() {
    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluOrtho2D(0.0, WIN_W, 0.0, WIN_H);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
}

int main(int argc, char** argv) {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WIN_W, WIN_H);
    glutCreateWindow("Pookie Pink Car - +0.1 Speed Boost");
    initGL(); resetGame();
    prevElapsedMs = glutGet(GLUT_ELAPSED_TIME);
    glutDisplayFunc(display); glutSpecialFunc(specialKeys);
    glutKeyboardFunc(keyboardKeys); glutTimerFunc(16, timerFunc, 0);
    glutMainLoop();
    return 0;
}
