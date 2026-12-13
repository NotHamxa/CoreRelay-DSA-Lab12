#include "raylib.h"
#include "generator.hpp"
#include <cmath>
#include <string>
#include <vector>
using namespace std;
using namespace relay;

const int screenW = 1100;
const int screenH = 720;
const int boardX = 70;
const int boardY = 100;
const int boardMax = 540;  // board area in pixels
const int panelX = 650;
const float tickSeconds = 0.5f;

enum Mode { Planning, Running, Paused };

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
    int w = MeasureText(b.label, 18);
    DrawText(b.label, (int)(b.rect.x + (b.rect.width - w) / 2), (int)(b.rect.y + 11), 18, DARKGRAY);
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

// mouse position -> board cell, false if outside the board
bool cellAt(const Level& level, Vector2 mouse, Cell& cell)
{
    int tile = tileSizeFor(level);
    float x = mouse.x - boardX;
    float y = mouse.y - boardY;
    if (x < 0 || y < 0 || x >= numCols(level) * tile || y >= numRows(level) * tile)
        return false;
    cell.col = (int)floor(x / tile);
    cell.row = (int)floor(y / tile);
    return true;
}

Vector2 cellCenter(Cell c, int tile)
{
    return {(float)(boardX + c.col * tile + tile / 2), (float)(boardY + c.row * tile + tile / 2)};
}

// "occupied by cart" -> "cart"
string causeText(const string& reason)
{
    string prefix = "occupied by ";
    if (reason.rfind(prefix, 0) == 0)
        return reason.substr(prefix.size());
    return reason;
}

string planLine(const vector<Plans::Command>& list)
{
    if (list.empty())
        return "(empty)";
    string text;
    for (int i = 0; i < (int)list.size(); i++)
    {
        if (i == 10)
        {
            text += " ...";
            break;
        }
        if (i > 0)
            text += " ";
        text += commandText(list[i]);
    }
    return text;
}

const Color robotColors[3] = {ORANGE, PURPLE, BLUE};

void drawBoard(const Simulation& sim, const Plans& plans, int selected)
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

    // planned routes, shifted a little so they don't overlap
    for (int r = 0; r < 3; r++)
    {
        float shift = (r - 1) * 5.0f;
        Vector2 prev = cellCenter(robotStart(level, (Robot)r), tile);
        for (const Plans::Command& cmd : commandsOf(plans, (Robot)r))
        {
            if (!cmd)
                continue;
            Vector2 next = cellCenter(*cmd, tile);
            DrawLineEx({prev.x + shift, prev.y + shift}, {next.x + shift, next.y + shift}, 3, Fade(robotColors[r], 0.7f));
            DrawCircleV({next.x + shift, next.y + shift}, 5, robotColors[r]);
            prev = next;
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
    const char* letters[3] = {"E", "S", "R"};
    for (int r = 0; r < 3; r++)
    {
        Vector2 c = cellCenter(sim.pos[r], tile);
        float radius = tile * 0.3f;
        if (r == selected)
        {
            DrawCircleV(c, radius + 7, YELLOW);
            DrawCircleLines((int)c.x, (int)c.y, radius + 7, BLACK);
        }
        DrawCircleV(c, radius, robotColors[r]);
        drawCenteredText(letters[r], (int)c.x, (int)c.y, 24, RAYWHITE);
        if (r == Runner && sim.hasCore)
        {
            DrawCircleLines((int)c.x, (int)c.y, radius + 3, GOLD);  // carrying the core
            DrawCircleV({c.x + radius - 4, c.y - radius + 4}, tile * 0.1f, GOLD);
        }
    }

    // blocked destinations from the last tick
    if (!sim.history.empty())
    {
        const TickLog& last = sim.history.back();
        for (int r = 0; r < 3; r++)
        {
            if (!last.robots[r].blocked)
                continue;
            Cell t = last.robots[r].target;
            Rectangle rect = {(float)(boardX + t.col * tile), (float)(boardY + t.row * tile), (float)tile, (float)tile};
            DrawRectangleLinesEx(rect, 4, RED);
            drawCenteredText("BLOCKED", (int)(rect.x + tile / 2), (int)rect.y + 12, 14, RED);
        }
    }
}

// one tick, then add its events to the list
void stepOnce(Simulation& sim, vector<string>& events)
{
    sim.stepTick();
    const TickLog& log = sim.history.back();
    for (int r = 0; r < 3; r++)
    {
        const RobotStep& s = log.robots[r];
        string who = string("Tick ") + to_string(log.tick) + ": " + robotName((Robot)r);
        if (s.blocked)
            events.push_back(who + " blocked at " + cellName(s.target) + " (" + causeText(s.reason) + ")");
        if (!s.event.empty())
            events.push_back(who + " " + s.event);
    }
    if (log.result == ReplayResult::Failed)
        events.push_back("Tick " + to_string(log.tick) + ": out of time, mission failed");
    while (events.size() > 7)
        events.erase(events.begin());
}

// manual style line for the latest blocked move
string blockedLine(const Simulation& sim)
{
    if (sim.history.empty())
        return "";
    const TickLog& last = sim.history.back();
    for (int r = 0; r < 3; r++)
    {
        const RobotStep& s = last.robots[r];
        if (s.blocked)
            return "Tick " + to_string(last.tick) + "   |   " + robotName((Robot)r) + " at " + cellName(s.at) +
                   "   |   " + cellName(s.target) + " blocked by " + causeText(s.reason) + "   |   Move retained";
    }
    return "";
}

Plans brokenPlan()
{
    Plans plans = trainingPlan();
    plans.engineer = {Cell{1, 1}, Cell{1, 0}};  // no waits
    return plans;
}

int main()
{
    InitWindow(screenW, screenH, "Core Relay");
    SetTargetFPS(60);

    Simulation sim;
    sim.load(trainingLevel());
    Plans plans;                       // editable plans
    Plans samplePlan = trainingPlan(); // reference plan for the fixed map, replay plan for a generated one
    bool fixedMap = true;
    string mapName = "Fixed training map";
    string message = "Click a robot, then click where it should go";
    vector<string> events;
    Mode mode = Planning;
    float timer = 0;
    int selected = -1;
    string seedText = "2026";
    bool seedFocus = false;

    Button runBtn = {{panelX, 320, 100, 40}, "Run"};
    Button pauseBtn = {{panelX + 110, 320, 100, 40}, "Pause"};
    Button stepBtn = {{panelX + 220, 320, 100, 40}, "Step"};
    Button resetBtn = {{panelX + 330, 320, 100, 40}, "Reset"};
    Button waitBtn = {{panelX, 370, 100, 40}, "Wait"};
    Button clearBtn = {{panelX + 110, 370, 100, 40}, "Clear plan"};
    Button sampleBtn = {{panelX + 220, 370, 100, 40}, "Sample"};
    Button brokenBtn = {{panelX + 330, 370, 100, 40}, "Broken"};
    Button fixedBtn = {{panelX, 420, 160, 40}, "Load fixed map"};
    Rectangle seedBox = {panelX + 170, 420, 120, 40};
    Button generateBtn = {{panelX + 300, 420, 130, 40}, "Generate"};

    while (!WindowShouldClose())
    {
        Vector2 mouse = GetMousePosition();
        bool leftClick = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

        // seed box
        if (leftClick)
            seedFocus = CheckCollisionPointRec(mouse, seedBox);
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

        // switching levels clears the old plans
        if (clicked(fixedBtn))
        {
            sim.load(trainingLevel());
            plans = Plans();
            samplePlan = trainingPlan();
            fixedMap = true;
            mapName = "Fixed training map";
            message = "Loaded the fixed map";
            events.clear();
            mode = Planning;
            selected = -1;
            timer = 0;
        }
        if (clicked(generateBtn))
        {
            unsigned int seed = seedText.empty() ? 0 : stoul(seedText);
            Mission m = generateMission(seed);
            if (m.ok)
            {
                sim.load(m.level);
                samplePlan = m.plans;
                fixedMap = false;
                mapName = "Seed " + to_string(seed) + ", attempt " + to_string(m.attempt);
                message = "Generated board, Sample loads the winning replay";
            }
            else
            {
                sim.load(trainingLevel());
                samplePlan = trainingPlan();
                fixedMap = true;
                mapName = "Fixed training map";
                message = "Generation failed, fixed map loaded";
            }
            plans = Plans();
            events.clear();
            mode = Planning;
            selected = -1;
            timer = 0;
        }

        // planning with the mouse
        Cell cell;
        if (leftClick && cellAt(sim.level, mouse, cell))
        {
            if (mode != Planning)
            {
                message = "Press Reset to edit the plan";
            }
            else
            {
                int robotHere = -1;
                for (int r = 0; r < 3; r++)
                    if (sim.pos[r] == cell)
                        robotHere = r;

                if (robotHere != -1 && robotHere != selected)
                {
                    selected = robotHere;
                    message = string(robotName((Robot)selected)) + " selected";
                }
                else if (selected != -1)
                {
                    string error;
                    if (addRoute(sim.level, plans, (Robot)selected, cell, error))
                        message = string(robotName((Robot)selected)) + " route to " + cellName(cell) + " added";
                    else
                        message = error + ", plan unchanged";
                }
                else
                {
                    message = "Select a robot first";
                }
            }
        }

        // plan buttons, only while planning
        bool editClicked = clicked(waitBtn) || clicked(clearBtn) || clicked(sampleBtn) || clicked(brokenBtn);
        if (editClicked && mode != Planning)
            message = "Press Reset to edit the plan";
        else if (editClicked)
        {
            if (clicked(waitBtn) || clicked(clearBtn))
            {
                if (selected == -1)
                    message = "Select a robot first";
                else if (clicked(waitBtn))
                {
                    addWait(plans, (Robot)selected);
                    message = string(robotName((Robot)selected)) + " waits one tick";
                }
                else
                {
                    clearPlan(plans, (Robot)selected);
                    message = string(robotName((Robot)selected)) + " plan cleared";
                }
            }
            if (clicked(sampleBtn))
            {
                plans = samplePlan;
                message = fixedMap ? "Reference plan loaded" : "Winning replay loaded";
            }
            if (clicked(brokenBtn))
            {
                if (fixedMap)
                {
                    plans = brokenPlan();
                    message = "Broken plan loaded (Engineer has no waits)";
                }
                else
                    message = "Broken plan is only for the fixed map";
            }
        }

        // playback
        if (clicked(runBtn) && sim.result == ReplayResult::Running)
        {
            if (mode == Planning)
                sim.start(plans);  // copy plans into the queues
            mode = Running;
        }
        if (clicked(pauseBtn) && mode == Running)
            mode = Paused;
        if (clicked(stepBtn) && mode != Running && sim.result == ReplayResult::Running)
        {
            if (mode == Planning)
                sim.start(plans);
            mode = Paused;
            stepOnce(sim, events);
        }
        if (clicked(resetBtn))
        {
            sim.reset();
            mode = Planning;
            timer = 0;
            events.clear();
            message = "Reset, plans kept";
        }

        // update
        if (mode == Running)
        {
            timer += GetFrameTime();
            while (timer >= tickSeconds && sim.result == ReplayResult::Running)
            {
                stepOnce(sim, events);
                timer -= tickSeconds;
            }
            if (sim.result != ReplayResult::Running)
            {
                mode = Paused;  // stop on victory or timeout
                timer = 0;
            }
        }

        // draw
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText("Core Relay", boardX, 30, 32, DARKGRAY);
        drawBoard(sim, plans, mode == Planning ? selected : -1);

        string blocked = blockedLine(sim);
        if (!blocked.empty())
            DrawText(blocked.c_str(), boardX, 665, 20, RED);

        DrawText(mapName.c_str(), panelX, 30, 20, DARKGRAY);
        DrawText(TextFormat("Tick %d / %d", sim.tick, tickLimit), panelX, 60, 28, MAROON);
        const char* modeText = mode == Planning ? "Planning" : (mode == Running ? "Running" : "Paused");
        DrawText(modeText, panelX + 250, 66, 20, mode == Running ? DARKGREEN : GRAY);

        DrawText(TextFormat("Gate: %s", sim.gateOpen ? "open" : "closed"), panelX, 105, 18, DARKGRAY);
        DrawText(TextFormat("Cart: %s at %s", sim.cartFrozen ? "frozen" : "moving", cellName(sim.cart).c_str()),
                 panelX + 200, 105, 18, DARKGRAY);
        DrawText(TextFormat("Core: %s", sim.hasCore ? "carried by Runner" : "not collected"), panelX, 130, 18, DARKGRAY);
        Color resultColor = DARKGRAY;
        string outcome = "in progress";
        if (sim.result == ReplayResult::Delivered)
        {
            resultColor = DARKGREEN;
            outcome = "core delivered on tick " + to_string(sim.tick);
        }
        if (sim.result == ReplayResult::Failed)
        {
            resultColor = RED;
            outcome = "failed, out of time";
        }
        DrawText(TextFormat("Outcome: %s", outcome.c_str()), panelX, 155, 18, resultColor);

        // one command row per robot, next command once the run started
        DrawText("Orders", panelX, 190, 20, GRAY);
        for (int r = 0; r < 3; r++)
        {
            int y = 215 + r * 30;
            DrawCircle(panelX + 8, y + 8, 8, robotColors[r]);
            if (r == selected && mode == Planning)
                DrawCircleLines(panelX + 8, y + 8, 11, BLACK);
            DrawText(planLine(commandsOf(plans, (Robot)r)).c_str(), panelX + 24, y, 16, DARKGRAY);
            if (mode != Planning)
            {
                string next = sim.queues[r].empty() ? "-" : commandText(sim.queues[r].front());
                DrawText(TextFormat("next: %s", next.c_str()), panelX + 350, y, 16, DARKBLUE);
            }
        }

        drawButton(runBtn, mode == Running);
        drawButton(pauseBtn, mode == Paused);
        drawButton(stepBtn, false);
        drawButton(resetBtn, false);
        drawButton(waitBtn, false);
        drawButton(clearBtn, false);
        drawButton(sampleBtn, false);
        drawButton(brokenBtn, false);
        drawButton(fixedBtn, false);
        DrawRectangleRec(seedBox, WHITE);
        DrawRectangleLinesEx(seedBox, 2, seedFocus ? BLUE : DARKGRAY);
        DrawText(seedText.c_str(), (int)seedBox.x + 10, (int)seedBox.y + 11, 18, DARKGRAY);
        drawButton(generateBtn, false);

        DrawText(message.c_str(), panelX, 475, 18, DARKBLUE);

        DrawText("Recent events", panelX, 510, 20, GRAY);
        for (int i = 0; i < (int)events.size(); i++)
            DrawText(events[i].c_str(), panelX, 538 + i * 22, 16, DARKGRAY);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
