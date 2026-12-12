#include "raylib.h"
#include <cmath>

const int gridSize = 5;
const int tileSize = 72;
const int boardX = 64;
const int boardY = 112;
const float tickSeconds = 0.5f;

struct Button
{
    Rectangle rect;
    const char* label;
};

bool clicked(Button b)
{
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), b.rect);
}

void drawButton(Button b, bool active)
{
    DrawRectangleRec(b.rect, active ? SKYBLUE : RAYWHITE);
    DrawRectangleLinesEx(b.rect, 2, DARKGRAY);
    int w = MeasureText(b.label, 20);
    DrawText(b.label, (int)(b.rect.x + (b.rect.width - w) / 2), (int)(b.rect.y + 12), 20, DARKGRAY);
}

int main()
{
    InitWindow(960, 640, "Core Relay Warm-up");
    SetTargetFPS(60);

    int tick = 0;
    bool running = false;
    float timer = 0;
    int selRow = -1, selCol = -1;  // -1 means nothing selected

    Button stepBtn = {{560, 112, 160, 44}, "Step"};
    Button runBtn = {{560, 168, 160, 44}, "Run"};
    Button pauseBtn = {{560, 224, 160, 44}, "Pause"};

    while (!WindowShouldClose())
    {
        // input
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            Vector2 mouse = GetMousePosition();
            float x = mouse.x - boardX;
            float y = mouse.y - boardY;
            if (x >= 0 && y >= 0 && x < gridSize * tileSize && y < gridSize * tileSize)
            {
                selCol = (int)floor(x / tileSize);
                selRow = (int)floor(y / tileSize);
            }
        }
        if (clicked(runBtn))
            running = true;
        if (clicked(pauseBtn))
            running = false;
        if (clicked(stepBtn) && !running)
            tick++;

        // update
        if (running)
        {
            timer += GetFrameTime();
            while (timer >= tickSeconds)
            {
                tick++;
                timer -= tickSeconds;
            }
        }

        // draw
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText("Core Relay warm-up", 64, 32, 28, DARKGRAY);
        DrawText(TextFormat("Tick %d", tick), 64, 72, 24, MAROON);

        for (int r = 0; r < gridSize; r++)
        {
            for (int c = 0; c < gridSize; c++)
            {
                int x = boardX + c * tileSize;
                int y = boardY + r * tileSize;
                Color color = (r + c) % 2 ? LIGHTGRAY : BEIGE;
                if (r == selRow && c == selCol)
                    color = GOLD;
                DrawRectangle(x, y, tileSize, tileSize, color);
                DrawRectangleLines(x, y, tileSize, tileSize, GRAY);
            }
        }

        drawButton(stepBtn, false);
        drawButton(runBtn, running);
        drawButton(pauseBtn, !running);
        DrawText(running ? "Running" : "Paused", 560, 296, 20, running ? DARKGREEN : MAROON);
        if (selRow >= 0)
            DrawText(TextFormat("Selected row %d, col %d", selRow, selCol), 560, 328, 20, DARKGRAY);
        else
            DrawText("No tile selected", 560, 328, 20, DARKGRAY);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
