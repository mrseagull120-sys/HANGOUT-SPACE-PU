#include "raylib.h"
#include "raymath.h"
#include <curl/curl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_PLAYERS 64
typedef struct {
  char id[48], name[24];
  float x, y, z, yaw;
} Player;
static char response[16384];
static size_t receive(char *p, size_t s, size_t n, void *u) {
  (void)u;
  size_t k = s * n;
  if (k >= sizeof(response))
    k = sizeof(response) - 1;
  memcpy(response, p, k);
  response[k] = 0;
  return s * n;
}
static void request(const char *url, const char *body) {
  CURL *c = curl_easy_init();
  if (!c)
    return;
  curl_easy_setopt(c, CURLOPT_URL, url);
  curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, 900);
  curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, receive);
  if (body) {
    curl_easy_setopt(c, CURLOPT_POST, 1L);
    curl_easy_setopt(c, CURLOPT_POSTFIELDS, body);
    curl_easy_setopt(c, CURLOPT_HTTPHEADER,
                     curl_slist_append(NULL, "Content-Type: application/json"));
  }
  curl_easy_perform(c);
  curl_easy_cleanup(c);
}
static int parse_players(Player *out) {
  int count = 0;
  char *p = response;
  while ((p = strchr(p, '{')) && count < MAX_PLAYERS) {
    Player q = {0};
    char *end = strchr(p, '}');
    if (!end)
      break;
    char obj[512];
    size_t n = (size_t)(end - p + 1);
    if (n >= sizeof(obj))
      break;
    memcpy(obj, p, n);
    obj[n] = 0;
    if (sscanf(obj,
               "{\"id\":\"%47[^\"]\",\"name\":\"%23[^\"]\",\"x\":%f,\"y\":%f,"
               "\"z\":%f,\"yaw\":%f",
               q.id, q.name, &q.x, &q.y, &q.z, &q.yaw) == 6)
      out[count++] = q;
    p = end + 1;
  }
  return count;
}
int main(void) {
  SetConfigFlags(FLAG_MSAA_4X_HINT);
  InitWindow(1280, 800, "Hangout | shared 3D room");
  SetTargetFPS(60);
  curl_global_init(CURL_GLOBAL_DEFAULT);
  const char *env = getenv("HANGOUT_SERVER");
  char base[256];
  snprintf(base, sizeof(base), "%s", env ? env : "http://127.0.0.1:3000");
  char posturl[300], geturl[300];
  snprintf(posturl, sizeof(posturl), "%s/player", base);
  snprintf(geturl, sizeof(geturl), "%s/players", base);
  char name[24] = "";
  int nameLen = 0, joined = 0;
  float x = 0, z = 0, yaw = 0, pitch = 0;
  Player others[MAX_PLAYERS];
  int otherCount = 0;
  double syncAt = 0;
  char id[48];
  snprintf(id, sizeof(id), "%ld-%d", (long)time(NULL),
           GetRandomValue(10000, 99999));
  while (!WindowShouldClose()) {
    float dt = GetFrameTime();
    if (!joined) {
      int key = GetCharPressed();
      while (key > 0) {
        if (key >= 32 && key <= 125 && nameLen < 18) {
          name[nameLen++] = (char)key;
          name[nameLen] = 0;
        }
        key = GetCharPressed();
      }
      if (IsKeyPressed(KEY_BACKSPACE) && nameLen) {
        name[--nameLen] = 0;
      }
      if (IsKeyPressed(KEY_ENTER) && nameLen > 0)
        joined = 1;
      BeginDrawing();
      ClearBackground((Color){18, 25, 36, 255});
      DrawText("HANGOUT", 70, 65, 20, (Color){112, 225, 199, 255});
      DrawText("One room. Everyone's welcome.", 70, 115, 44, RAYWHITE);
      DrawText("Choose a username to step inside", 72, 208, 20,
               (Color){169, 181, 198, 255});
      DrawRectangleRounded((Rectangle){70, 260, 390, 64}, .18f, 8,
                           (Color){35, 47, 63, 255});
      DrawText(name, 90, 278, 26, RAYWHITE);
      DrawText("_", 90 + MeasureText(name, 26), 278, 26,
               (Color){112, 225, 199, 255});
      DrawText("ENTER TO JOIN  •  WASD MOVE  •  MOUSE LOOK", 72, 348, 14,
               (Color){112, 225, 199, 255});
      DrawText("Your friends appear here when they join the same server.", 72,
               390, 16, (Color){130, 145, 164, 255});
      EndDrawing();
      continue;
    }
    if (IsKeyPressed(KEY_ESCAPE))
      DisableCursor();
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
      EnableCursor();
    Vector2 md = GetMouseDelta();
    yaw -= md.x * .0028f;
    pitch = Clamp(pitch - md.y * .002f, -1.0f, 1.0f);
    Vector3 forward = {sinf(yaw), 0, cosf(yaw)},
            right = {cosf(yaw), 0, -sinf(yaw)};
    float speed = 5.0f * dt;
    if (IsKeyDown(KEY_W)) {
      x += forward.x * speed;
      z += forward.z * speed;
    }
    if (IsKeyDown(KEY_S)) {
      x -= forward.x * speed;
      z -= forward.z * speed;
    }
    if (IsKeyDown(KEY_A)) {
      x -= right.x * speed;
      z -= right.z * speed;
    }
    if (IsKeyDown(KEY_D)) {
      x += right.x * speed;
      z += right.z * speed;
    }
    x = Clamp(x, -17, 17);
    z = Clamp(z, -17, 17);
    if (GetTime() - syncAt > .12) {
      char body[512];
      snprintf(body, sizeof(body),
               "{\"id\":\"%s\",\"name\":\"%s\",\"x\":%.3f,\"y\":1,\"z\":%.3f,"
               "\"yaw\":%.3f}",
               id, name, x, z, yaw);
      request(posturl, body);
      request(geturl, NULL);
      otherCount = parse_players(others);
      syncAt = GetTime();
    }
    Camera3D cam = {0};
    cam.position = (Vector3){x, 1.7f, z};
    cam.target = (Vector3){x + sinf(yaw) * cosf(pitch), 1.7f + sinf(pitch),
                           z + cosf(yaw) * cosf(pitch)};
    cam.up = (Vector3){0, 1, 0};
    cam.fovy = 70;
    cam.projection = CAMERA_PERSPECTIVE;
    BeginDrawing();
    ClearBackground((Color){18, 25, 36, 255});
    BeginMode3D(cam);
    DrawPlane((Vector3){0, 0, 0}, (Vector2){40, 40}, (Color){42, 57, 65, 255});
    DrawGrid(40, 1);
    DrawCube((Vector3){0, 2.4f, 0}, 5, .3f, 5, (Color){44, 67, 73, 255});
    DrawCubeWires((Vector3){0, 2.4f, 0}, 5, .3f, 5, (Color){93, 151, 143, 255});
    for (int i = 0; i < otherCount; i++) {
      if (strcmp(others[i].id, id) == 0)
        continue;
      Vector3 at = {others[i].x, 0.9f, others[i].z};
      DrawCylinder(at, .35f, .35f, 1.8f, 12, (Color){104, 194, 174, 255});
      DrawSphere((Vector3){at.x, at.y + 1.15f, at.z}, .35f,
                 (Color){231, 190, 143, 255});
    }
    EndMode3D();
    DrawRectangle(0, 0, GetScreenWidth(), 52, (Color){12, 18, 27, 220});
    DrawText("HANGOUT", 22, 17, 18, (Color){112, 225, 199, 255});
    DrawText(TextFormat("ROOM 01   •   %d HERE", otherCount),
             GetScreenWidth() - 190, 19, 13, (Color){173, 189, 201, 255});
    DrawRectangle(20, GetScreenHeight() - 52, 260, 34,
                  (Color){12, 18, 27, 210});
    DrawText(TextFormat("WASD move   •   %s", name), 32, GetScreenHeight() - 43,
             14, RAYWHITE);
    DrawCircle(GetScreenWidth() / 2, GetScreenHeight() / 2, 3,
               (Color){230, 245, 236, 190});
    EndDrawing();
  }
  curl_global_cleanup();
  CloseWindow();
  return 0;
}
