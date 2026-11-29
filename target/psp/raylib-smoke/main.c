/* The smallest raylib program that proves the adapter runs on lane B. */
#include <pspkernel.h>
#include <raylib.h>

PSP_MODULE_INFO("RaylibSmoke", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

int main(void) {
  InitWindow(480, 272, "raylib smoke");
  SetTargetFPS(60);
  int frames = 0;
  while (!WindowShouldClose() && frames < 120) {
    BeginDrawing();
    ClearBackground(RAYWHITE);
    DrawText("raylib on lane B", 20, 20, 20, BLACK);
    EndDrawing();
    ++frames;
  }
  CloseWindow();
  return 0;
}
