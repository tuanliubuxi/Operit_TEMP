/*
 * Bullet Survival — raylib Android demo (pure C)
 * Touch joystick to move, auto-aim + auto-fire on nearest enemy.
 *
 * Rendering happens in a fixed logical 720x1280 space, letterboxed to the
 * actual screen. The main loop converts touch coords screen -> logical and
 * stores them in gTouchDown/gTouchPos. Update() only ever sees logical coords.
 */
#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define LOGICAL_W 720
#define LOGICAL_H 1280
#define MAX_ENEMIES 512
#define MAX_BULLETS 1024
#define MAX_PICKUPS 32
#define JOY_MAX 90.0f
#define JOY_DEAD 8.0f

typedef struct { Vector2 pos; float radius; int hp; float speed; float hitFlash; int kind; } Enemy;
typedef struct { Vector2 pos; Vector2 vel; float life; } Bullet;
typedef struct { Vector2 pos; float life; } Pickup;

/* ---------- game state ---------- */
static Vector2 gPlayer;
static float   gPlayerHp, gPlayerMaxHp;
static float   gFireCd, gFireRate;
static Bullet  gBullets[MAX_BULLETS];
static Enemy   gEnemies[MAX_ENEMIES];
static Pickup  gPickups[MAX_PICKUPS];
static int     gEnemyCount, gBulletCount, gPickupCount;
static float   gSpawnTimer, gSpawnInterval, gEnemySpeedMul, gWaveTimer;
static int     gScore, gWave, gGameOver;
static float   gShake, gDamageFlash;

/* ---------- input (logical space, written by main loop) ---------- */
static int     gTouchDown      = 0;
static Vector2 gTouchPos       = { 0, 0 };
static int     gTouchWasDown   = 0;
static int     gJoyActive      = 0;
static Vector2 gJoyOrigin      = { 0, 0 };
static Vector2 gJoyPos         = { 0, 0 };
static Vector2 gMoveDir        = { 0, 0 };
static int     gTap            = 0;

static float RndRange(float a, float b) { return a + (b - a) * ((float)rand() / (float)RAND_MAX); }

static void ResetGame(void) {
    gPlayer = (Vector2){ LOGICAL_W * 0.5f, LOGICAL_H * 0.65f };
    gPlayerHp = gPlayerMaxHp = 100.0f;
    gFireCd = 0.0f; gFireRate = 0.16f;
    gEnemyCount = gBulletCount = gPickupCount = 0;
    gSpawnTimer = 0.0f; gSpawnInterval = 0.75f;
    gEnemySpeedMul = 1.0f; gWaveTimer = 0.0f;
    gScore = 0; gWave = 0; gGameOver = 0;
    gShake = 0.0f; gDamageFlash = 0.0f;
    gJoyActive = 0; gMoveDir = (Vector2){ 0, 0 };
    gTouchWasDown = 0; gTap = 0;
}

static void SpawnEnemy(void) {
    if (gEnemyCount >= MAX_ENEMIES) return;
    Enemy *e = &gEnemies[gEnemyCount++];
    int side = GetRandomValue(0, 3);
    Vector2 p;
    if (side == 0)      p = (Vector2){ RndRange(0, LOGICAL_W), -40.0f };
    else if (side == 1) p = (Vector2){ RndRange(0, LOGICAL_W), (float)LOGICAL_H + 40.0f };
    else if (side == 2) p = (Vector2){ -40.0f, RndRange(0, LOGICAL_H) };
    else                p = (Vector2){ (float)LOGICAL_W + 40.0f, RndRange(0, LOGICAL_H) };

    int kind = (GetRandomValue(0, 100) < 15) ? 1 : 0;
    e->pos = p;
    e->kind = kind;
    e->radius = kind ? 26.0f : 18.0f;
    e->hp = kind ? 4 : 2;
    e->speed = (kind ? 60.0f : 95.0f) * gEnemySpeedMul * RndRange(0.85f, 1.15f);
    e->hitFlash = 0.0f;
}

static void SpawnBullet(void) {
    if (gBulletCount >= MAX_BULLETS) return;
    Enemy *target = NULL;
    float best = 1e12f;
    for (int i = 0; i < gEnemyCount; i++) {
        float d = Vector2DistanceSqr(gPlayer, gEnemies[i].pos);
        if (d < best) { best = d; target = &gEnemies[i]; }
    }
    Vector2 dir = { 0, -1 };
    if (target) dir = Vector2Normalize(Vector2Subtract(target->pos, gPlayer));
    Bullet *b = &gBullets[gBulletCount++];
    b->pos = gPlayer;
    b->vel = Vector2Scale(dir, 760.0f);
    b->life = 1.6f;
}

/* Touch -> joystick direction. Uses globals filled by main loop. */
static void ProcessInput(void) {
    if (gTouchDown) {
        if (!gTouchWasDown) {
            gTouchWasDown = 1;
            gJoyActive = 1;
            gJoyOrigin = gTouchPos;
            gJoyPos = gTouchPos;
            gTap = 1;
        } else {
            gJoyPos = gTouchPos;
        }
        Vector2 d = Vector2Subtract(gJoyPos, gJoyOrigin);
        float len = Vector2Length(d);
        if (len > JOY_MAX) { d = Vector2Scale(d, JOY_MAX / len); len = JOY_MAX; }
        gMoveDir = (len > JOY_DEAD) ? Vector2Scale(d, 1.0f / JOY_MAX) : (Vector2){ 0, 0 };
        if (len > 24.0f) gTap = 0;
    } else {
        gTouchWasDown = 0;
        gJoyActive = 0;
        gMoveDir = (Vector2){ 0, 0 };
    }
}

static void Update(float dt) {
    if (gShake > 0) gShake -= dt * 4.0f;
    if (gDamageFlash > 0) gDamageFlash -= dt * 2.5f;

    ProcessInput();

    if (gGameOver) {
        if (gTap) { gTap = 0; ResetGame(); }
        return;
    }

    /* player movement */
    float moveSpeed = 340.0f;
    gPlayer.x += gMoveDir.x * moveSpeed * dt;
    gPlayer.y += gMoveDir.y * moveSpeed * dt;
    float pad = 24.0f;
    if (gPlayer.x < pad) gPlayer.x = pad;
    if (gPlayer.x > LOGICAL_W - pad) gPlayer.x = LOGICAL_W - pad;
    if (gPlayer.y < pad) gPlayer.y = pad;
    if (gPlayer.y > LOGICAL_H - pad) gPlayer.y = LOGICAL_H - pad;

    /* auto fire */
    gFireCd -= dt;
    if (gFireCd <= 0.0f) { gFireCd = gFireRate; SpawnBullet(); }

    /* spawn + waves */
    gSpawnTimer -= dt;
    if (gSpawnTimer <= 0.0f) { gSpawnTimer = gSpawnInterval; SpawnEnemy(); }
    gWaveTimer += dt;
    if (gWaveTimer >= 12.0f) {
        gWaveTimer = 0.0f;
        gWave++;
        gEnemySpeedMul += 0.08f;
        gSpawnInterval = fmaxf(0.22f, gSpawnInterval * 0.9f);
    }

    /* bullets */
    for (int i = 0; i < gBulletCount; i++) {
        gBullets[i].pos = Vector2Add(gBullets[i].pos, Vector2Scale(gBullets[i].vel, dt));
        gBullets[i].life -= dt;
        if (gBullets[i].life <= 0.0f) { gBullets[i] = gBullets[--gBulletCount]; i--; }
    }

    /* enemies */
    for (int i = 0; i < gEnemyCount; i++) {
        Enemy *e = &gEnemies[i];
        if (e->hitFlash > 0) e->hitFlash -= dt * 6.0f;
        Vector2 dir = Vector2Normalize(Vector2Subtract(gPlayer, e->pos));
        e->pos = Vector2Add(e->pos, Vector2Scale(dir, e->speed * dt));

        /* touch player */
        if (Vector2Distance(e->pos, gPlayer) < e->radius + 18.0f) {
            gPlayerHp -= e->kind ? 18.0f : 10.0f;
            gDamageFlash = 1.0f; gShake = 1.0f;
            e->hp = 0;
        }

        /* shot by bullets */
        for (int j = 0; j < gBulletCount; j++) {
            if (Vector2Distance(gBullets[j].pos, e->pos) < e->radius) {
                e->hp--;
                e->hitFlash = 1.0f;
                gBullets[j] = gBullets[--gBulletCount];
                j--;
                if (e->hp <= 0) break;
            }
        }

        if (e->hp <= 0) {
            gScore += e->kind ? 20 : 10;
            if (GetRandomValue(0, 100) < 12 && gPickupCount < MAX_PICKUPS)
                gPickups[gPickupCount++] = (Pickup){ e->pos, 12.0f };
            gEnemies[i] = gEnemies[--gEnemyCount];
            i--;
        }
    }

    /* pickups */
    for (int i = 0; i < gPickupCount; i++) {
        gPickups[i].life -= dt;
        if (Vector2Distance(gPickups[i].pos, gPlayer) < 28.0f) {
            gPlayerHp = fminf(gPlayerMaxHp, gPlayerHp + 15.0f);
            gPickups[i].life = 0.0f;
        }
        if (gPickups[i].life <= 0.0f) { gPickups[i] = gPickups[--gPickupCount]; i--; }
    }

    if (gPlayerHp <= 0.0f) { gPlayerHp = 0.0f; gGameOver = 1; }
}

static void Draw(void) {
    ClearBackground((Color){ 14, 17, 28, 255 });

    for (int x = 0; x < LOGICAL_W; x += 72) DrawLine(x, 0, x, LOGICAL_H, (Color){ 30, 36, 56, 255 });
    for (int y = 0; y < LOGICAL_H; y += 72) DrawLine(0, y, LOGICAL_W, y, (Color){ 30, 36, 56, 255 });

    for (int i = 0; i < gPickupCount; i++) {
        if (gPickups[i].life < 4.0f && ((int)(gPickups[i].life * 8) % 2)) continue;
        DrawCircleV(gPickups[i].pos, 10, (Color){ 90, 230, 140, 255 });
        DrawCircleV(gPickups[i].pos, 5, (Color){ 210, 255, 225, 255 });
    }
    for (int i = 0; i < gBulletCount; i++) {
        DrawCircleV(gBullets[i].pos, 6, (Color){ 255, 235, 120, 255 });
        DrawCircleV(gBullets[i].pos, 3, (Color){ 255, 255, 255, 255 });
    }
    for (int i = 0; i < gEnemyCount; i++) {
        Enemy *e = &gEnemies[i];
        Color c = e->kind ? (Color){ 230, 80, 160, 255 } : (Color){ 220, 90, 60, 255 };
        if (e->hitFlash > 0) c = (Color){ 255, 255, 255, 255 };
        DrawCircleV(e->pos, e->radius, c);
        DrawCircleV(e->pos, e->radius * 0.55f, (Color){ 40, 20, 30, 255 });
    }
    DrawCircleV(gPlayer, 22, (Color){ 70, 170, 255, 255 });
    DrawCircleV(gPlayer, 12, (Color){ 190, 235, 255, 255 });

    /* HUD */
    int bw = 260, bh = 18;
    DrawRectangle(20, 20, bw, bh, (Color){ 40, 46, 70, 255 });
    DrawRectangle(20, 20, (int)(bw * (gPlayerHp / gPlayerMaxHp)), bh, (Color){ 80, 220, 120, 255 });
    DrawRectangleLines(20, 20, bw, bh, (Color){ 120, 140, 180, 255 });

    char buf[64];
    snprintf(buf, sizeof(buf), "SCORE %d", gScore);
    DrawText(buf, 20, 48, 30, RAYWHITE);
    snprintf(buf, sizeof(buf), "WAVE %d", gWave + 1);
    DrawText(buf, LOGICAL_W - 160, 20, 30, (Color){ 255, 210, 90, 255 });

    if (gDamageFlash > 0)
        DrawRectangle(0, 0, LOGICAL_W, LOGICAL_H, (Color){ 255, 40, 40, (unsigned char)(90 * gDamageFlash) });

    if (gJoyActive) {
        DrawCircleV(gJoyOrigin, JOY_MAX, (Color){ 255, 255, 255, 18 });
        DrawCircleLinesV(gJoyOrigin, JOY_MAX, (Color){ 255, 255, 255, 120 });
        DrawCircleV(gJoyPos, 30, (Color){ 255, 255, 255, 150 });
    }

    if (gGameOver) {
        DrawRectangle(0, 0, LOGICAL_W, LOGICAL_H, (Color){ 0, 0, 0, 160 });
        int tw = MeasureText("GAME OVER", 52);
        DrawText("GAME OVER", (LOGICAL_W - tw) / 2, LOGICAL_H / 2 - 80, 52, RAYWHITE);
        snprintf(buf, sizeof(buf), "Score: %d", gScore);
        tw = MeasureText(buf, 34);
        DrawText(buf, (LOGICAL_W - tw) / 2, LOGICAL_H / 2 - 10, 34, (Color){ 255, 210, 90, 255 });
        const char *hint = "Tap to restart";
        tw = MeasureText(hint, 28);
        DrawText(hint, (LOGICAL_W - tw) / 2, LOGICAL_H / 2 + 60, 28, (Color){ 180, 190, 220, 255 });
    }
}

int main(void) {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(LOGICAL_W, LOGICAL_H, "Bullet Survival");
    SetTargetFPS(60);
    ResetGame();

    Camera2D cam = { 0 };

    while (!WindowShouldClose()) {
        int sw = GetScreenWidth(), sh = GetScreenHeight();
        float scale = fminf((float)sw / LOGICAL_W, (float)sh / LOGICAL_H);
        float offX = (sw - LOGICAL_W * scale) * 0.5f;
        float offY = (sh - LOGICAL_H * scale) * 0.5f;

        /* letterbox camera: screen (offX,offY) maps to world (0,0) */
        float shx = 0, shy = 0;
        if (gShake > 0) { shx = RndRange(-1, 1) * 8.0f * gShake * scale; shy = RndRange(-1, 1) * 8.0f * gShake * scale; }
        cam.offset = (Vector2){ offX + shx, offY + shy };
        cam.target = (Vector2){ 0, 0 };
        cam.rotation = 0.0f;
        cam.zoom = scale;

        /* screen -> logical for touch, using the same camera transform */
        gTouchDown = (GetTouchPointCount() > 0);
        if (gTouchDown) {
            Vector2 t = GetTouchPosition(0);
            Vector2 w = GetScreenToWorld2D(t, cam);
            gTouchPos = w;
        }

        Update(GetFrameTime());

        BeginDrawing();
        ClearBackground((Color){ 0, 0, 0, 255 });
        BeginMode2D(cam);
        Draw();
        EndMode2D();
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
