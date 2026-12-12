#include "raylib.h"
#include "generator.hpp"
#include <string>
using namespace std;
using namespace relay;

const int screenW = 1000;
const int screenH = 700;
const int boardX = 70;
const int boardY = 100;
const int boardMax = 540;  // board area in pixels
const int panelX = 650;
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
    DrawText(b.label, (int)(b.rect.x + (b.rect.width - w) / 2), (int)(b.rect.y + 10), 20, DARKGRAY);
}

int tileSizeFor(const Level& level)
{
    int size = boardMax / max(numRows(level), numCols(level));
    return min(size, 100);
}

void drawCenteredText(const char* text, int cx, int cy, int fontSize, Color color)
{
    int w = MeasureText(text, fontSize);
    DrawText(text, cx - w / 2, cy - fontSize / 2, fontSize, color);
}

void drawBoard(const Simulation& sim)
{
    const Level& level = sim.level;
    int tile = tileSizeFor(level);

    // column letters and row numbers
    for (int c = 0; c < numCols(level); c++)
        drawCenteredText(TextFormat("%c", 'A' + c), boardX + c * tile + tile / 2, boardY - 18, 20, DARKGRAY);
    for (int r = 0; r < numRows(level); r++)
        drawCenteredText(TextFormat("%d", r + 1), boardX - 22, boardY + r * tile + tile / 2, 20, DARKGRAY);

    for (int r = 0; r < numRows(level); r++)
    {
        for (int c = 0; c < numCols(level); c++)
        {
            Cell cell = {r, c};
            int x = boardX + c * tile;
            int y = boardY + r * tile;
            int cx = x + tile / 2;
            Tile t = tileAt(level, cell);

            Color color = {235, 232, 220, 255};
            const char* label = "";
            if (t == Tile::Wall)
                color = {70, 70, 80, 255};
            else if (t == Tile::Plate)
            {
                color = sim.gateOpen ? Color{250, 190, 90, 255} : Color{240, 215, 160, 255};
                label = "Plate";
            }
            else if (t == Tile::Gate)
            {
                color = sim.gateOpen ? Color{170, 225, 160, 255} : Color{190, 70, 70, 255};
                label = sim.gateOpen ? "Open" : "Closed";
            }
            else if (t == Tile::Switch)
            {
                color = sim.cartFrozen ? Color{170, 130, 220, 255} : Color{215, 195, 240, 255};
                label = "Switch";
            }
            else if (t == Tile::Exit)
            {
                color = {120, 200, 140, 255};
                label = "Exit";
            }
            else if (t == Tile::Parking)
            {
                color = {175, 205, 230, 255};
                label = "Park";
            }

            DrawRectangle(x, y, tile, tile, color);
            DrawRectangleLines(x, y, tile, tile, GRAY);
            if (t == Tile::Gate && !sim.gateOpen)
            {
                for (int i = 1; i < 4; i++)  // bars on a closed gate
                    DrawRectangle(x + i * tile / 4 - 2, y + 4, 4, tile - 8, {120, 30, 30, 255});
            }
            if (label[0] != '\0')
                drawCenteredText(label, cx, y + tile - 12, 14, DARKGRAY);

            if (t == Tile::Core && !sim.hasCore)
            {
                DrawCircle(cx, y + tile / 2, tile * 0.18f, GOLD);
                DrawCircleLines(cx, y + tile / 2, tile * 0.18f, ORANGE);
                drawCenteredText("Core", cx, y + tile - 12, 14, DARKGRAY);
            }
        }
    }

    // cart
    int cartX = boardX + sim.cart.col * tile;
    int cartY = boardY + sim.cart.row * tile;
    Rectangle cartRect = {(float)cartX + tile * 0.15f, (float)cartY + tile * 0.25f, tile * 0.7f, tile * 0.4f};
    DrawRectangleRounded(cartRect, 0.3f, 6, sim.cartFrozen ? Color{110, 110, 160, 255} : BROWN);
    drawCenteredText("Cart", cartX + tile / 2, cartY + (int)(tile * 0.45f), 16, RAYWHITE);
    drawCenteredText(sim.cartFrozen ? "frozen" : "moving", cartX + tile / 2, cartY + tile - 12, 14, DARKGRAY);

    // robots
    Color colors[3] = {ORANGE, PURPLE, BLUE};
    const char* letters[3] = {"E", "S", "R"};
    for (int r = 0; r < 3; r++)
    {
        int cx = boardX + sim.pos[r].col * tile + tile / 2;
        int cy = boardY + sim.pos[r].row * tile + tile / 2;
        float radius = tile * 0.3f;
        DrawCircle(cx, cy, radius, colors[r]);
        drawCenteredText(letters[r], cx, cy, 24, RAYWHITE);
        if (r == Runner && sim.hasCore)
        {
            DrawCircleLines(cx, cy, radius + 3, GOLD);  // carrying the core
            DrawCircle(cx + (int)radius - 4, cy - (int)radius + 4, tile * 0.1f, GOLD);
        }
    }
}

int main()
{
    InitWindow(screenW, screenH, "Core Relay");
    SetTargetFPS(60);

    Simulation sim;
    sim.load(trainingLevel());
    Plans plans = trainingPlan();
    string mapName = "Fixed training map";
    string message = "";
    bool started = false;
    bool running = false;
    float timer = 0;
    string seedText = "2026";
    bool seedFocus = false;

    Button runBtn = {{panelX, 330, 100, 40}, "Run"};
    Button pauseBtn = {{panelX + 110, 330, 100, 40}, "Pause"};
    Button stepBtn = {{panelX + 220, 330, 100, 40}, "Step"};
    Button fixedBtn = {{panelX, 450, 320, 40}, "Load fixed map"};
    Rectangle seedBox = {panelX, 530, 150, 40};
    Button generateBtn = {{panelX + 160, 530, 160, 40}, "Generate"};

    while (!WindowShouldClose())
    {
        // input
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            seedFocus = CheckCollisionPointRec(GetMousePosition(), seedBox);
        if (seedFocus)
        {
            int ch = GetCharPressed();
            while (ch > 0)
            {
                if (ch >= '0' && ch <= '9' && seedText.size() < 9)
                    seedText += (char)ch;
                ch = GetCharPressed();
            }
            if (IsKeyPressed(KEY_BACKSPACE) && !seedText.empty())
                seedText.pop_back();
        }

        if (clicked(fixedBtn))
        {
            sim.load(trainingLevel());
            plans = trainingPlan();
            mapName = "Fixed training map";
            message = "Loaded the fixed map";
            started = running = false;
            timer = 0;
        }
        if (clicked(generateBtn))
        {
            unsigned int seed = seedText.empty() ? 0 : stoul(seedText);
            Mission m = generateMission(seed);
            if (m.ok)
            {
                sim.load(m.level);
                plans = m.plans;
                mapName = "Seed " + to_string(seed) + ", attempt " + to_string(m.attempt);
                message = "Generated a winning board";
            }
            else
            {
                sim.load(trainingLevel());
                plans = trainingPlan();
                mapName = "Fixed training map";
                message = "Generation failed, fixed map loaded";
            }
            started = running = false;
            timer = 0;
        }

        if (clicked(runBtn) && sim.result == ReplayResult::Running)
        {
            if (!started)
                sim.start(plans);
            started = running = true;
        }
        if (clicked(pauseBtn))
            running = false;
        if (clicked(stepBtn) && !running && sim.result == ReplayResult::Running)
        {
            if (!started)
                sim.start(plans);
            started = true;
            sim.stepTick();
        }

        // update
        if (running)
        {
            timer += GetFrameTime();
            while (timer >= tickSeconds && sim.result == ReplayResult::Running)
            {
                sim.stepTick();
                timer -= tickSeconds;
            }
            if (sim.result != ReplayResult::Running)
                running = false;
        }

        // draw
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText("Core Relay", boardX, 30, 32, DARKGRAY);
        drawBoard(sim);

        DrawText(mapName.c_str(), panelX, 40, 20, DARKGRAY);
        DrawText(TextFormat("Tick %d / %d", sim.tick, tickLimit), panelX, 90, 28, MAROON);
        DrawText(TextFormat("Gate: %s", sim.gateOpen ? "open" : "closed"), panelX, 140, 20, DARKGRAY);
        DrawText(TextFormat("Cart: %s at %s", sim.cartFrozen ? "frozen" : "moving", cellName(sim.cart).c_str()),
                 panelX, 170, 20, DARKGRAY);
        DrawText(TextFormat("Core: %s", sim.hasCore ? "carried by Runner" : "not collected"), panelX, 200, 20, DARKGRAY);

        Color resultColor = DARKGRAY;
        if (sim.result == ReplayResult::Delivered)
            resultColor = DARKGREEN;
        if (sim.result == ReplayResult::Failed)
            resultColor = RED;
        DrawText(TextFormat("Result: %s", resultText(sim.result).c_str()), panelX, 230, 20, resultColor);
        DrawText(running ? "Running" : "Paused", panelX, 290, 20, running ? DARKGREEN : GRAY);

        drawButton(runBtn, running);
        drawButton(pauseBtn, started && !running);
        drawButton(stepBtn, false);

        DrawText("Maps", panelX, 420, 20, GRAY);
        drawButton(fixedBtn, false);
        DrawText("Seed", panelX, 505, 20, GRAY);
        DrawRectangleRec(seedBox, WHITE);
        DrawRectangleLinesEx(seedBox, 2, seedFocus ? BLUE : DARKGRAY);
        DrawText(seedText.c_str(), panelX + 10, 540, 20, DARKGRAY);
        drawButton(generateBtn, false);
        DrawText(message.c_str(), panelX, 590, 20, DARKBLUE);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
