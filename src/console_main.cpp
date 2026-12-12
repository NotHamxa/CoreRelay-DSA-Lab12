#include "board.hpp"
#include "generator.hpp"
#include "maze.hpp"
#include "simulation.hpp"
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
using namespace std;
using namespace relay;

string routeText(const vector<Cell>& route)
{
    if (route.empty())
        return "(no moves)";
    string text;
    for (int i = 0; i < (int)route.size(); i++)
    {
        if (i > 0)
            text += ", ";
        text += cellName(route[i]);
    }
    return text;
}

bool check(string name, bool ok)
{
    cout << (ok ? "  PASS  " : "  FAIL  ") << name << endl;
    return ok;
}

// Task 1
bool testRouting()
{
    Level level = trainingLevel();
    vector<Cell> route;
    bool ok = true;
    cout << "Task 1 - BFS routing on the training map" << endl;

    bool found = findPath(level, {2, 0}, {2, 4}, route);
    cout << "  A3 -> E3: " << (found ? routeText(route) : "rejected") << endl;
    vector<Cell> expected = {{2, 1}, {2, 2}, {2, 3}, {2, 4}};
    ok &= check("A3 -> E3 gives B3, C3, D3, E3 with the gate closed", found && route == expected);

    ok &= check("A3 -> C2 rejected (wall)", !findPath(level, {2, 0}, {1, 2}, route));
    ok &= check("A3 -> F3 rejected (out of bounds)", !findPath(level, {2, 0}, {2, 5}, route));

    found = findPath(level, {2, 0}, {2, 0}, route);
    ok &= check("A3 -> A3 adds zero moves", found && route.empty());

    found = findPath(level, {1, 0}, {1, 1}, route);
    cout << "  A2 -> B2: " << routeText(route) << endl;
    ok &= check("A2 -> B2 is one move", found && route.size() == 1);

    ok &= check("A3 -> E3 unreachable when gate is blocked", !findPath(level, {2, 0}, {2, 4}, route, true));

    cout << (ok ? "All routing checks passed" : "Some routing checks failed") << endl;
    return ok;
}

// Task 5
bool testMaze(unsigned int seed)
{
    cout << "Task 5 - DFS maze, seed " << seed << endl;
    mt19937 rng(seed);
    Maze m = carveMaze(rng);
    for (string row : m.terrain)
        cout << "  " << row << endl;
    cout << "  rooms " << m.rooms << ", passages " << m.passages << ", floor " << m.floorTiles << endl;

    bool ok = check("9 rooms, 8 passages, 17 reachable floor tiles", mazeOk(m));

    mt19937 again(seed);
    ok &= check("same seed gives the same maze", carveMaze(again).terrain == m.terrain);

    Maze second = carveMaze(rng);  // reuse the same generator for a second attempt
    ok &= check("second maze from the same generator is also valid", mazeOk(second));
    return ok;
}

string planText(const vector<Plans::Command>& list)
{
    if (list.empty())
        return "(empty)";
    string text;
    for (int i = 0; i < (int)list.size(); i++)
    {
        if (i > 0)
            text += " -> ";
        text += commandText(list[i]);
    }
    return text;
}

// Task 2
bool testPlanner()
{
    Level level = trainingLevel();
    Plans plans;
    string error;
    bool ok = true;
    cout << "Task 2 - editable plans" << endl;

    addRoute(level, plans, Engineer, {1, 1}, error);
    addWait(plans, Engineer);
    addWait(plans, Engineer);
    addRoute(level, plans, Engineer, {1, 0}, error);
    addRoute(level, plans, Scout, {3, 1}, error);
    addRoute(level, plans, Runner, {2, 4}, error);
    for (int r = 0; r < 3; r++)
        cout << "  " << robotName((Robot)r) << ": " << planText(commandsOf(plans, (Robot)r)) << endl;

    Plans expected = trainingPlan();
    ok &= check("plans match the reference training plan",
                plans.engineer == expected.engineer && plans.scout == expected.scout && plans.runner == expected.runner);

    vector<Plans::Command> before = plans.runner;
    bool added = addRoute(level, plans, Runner, {1, 2}, error);
    cout << "  Runner -> C2: " << (added ? "added" : "rejected, " + error) << endl;
    ok &= check("wall waypoint C2 rejected and plan unchanged", !added && plans.runner == before);

    addRoute(level, plans, Runner, {2, 4}, error);
    ok &= check("selecting the current endpoint adds zero moves", plans.runner == before);

    Plans waitOnly;
    addWait(waitOnly, Scout);
    ok &= check("a Wait leaves the planned end unchanged", plannedEnd(level, waitOnly, Scout) == level.scout);
    return ok;
}

bool testQueues()
{
    Simulation sim;
    sim.load(trainingLevel());
    Plans plans;
    plans.engineer = {nullopt};
    plans.runner = {Cell{2, 1}, Cell{2, 2}};
    sim.start(plans);
    bool ok = true;
    cout << "Task 2 - command queues" << endl;

    RobotStep s = sim.moveRobot(Engineer);
    ok &= check("Wait: stays and Wait is removed", !s.moved && sim.queues[Engineer].empty());

    s = sim.moveRobot(Scout);
    ok &= check("Empty queue: stays on the current tile", !s.moved && s.at == sim.level.scout);

    s = sim.moveRobot(Runner);
    ok &= check("Legal move: moves to B3 and Move is removed", s.moved && s.at == Cell{2, 1} && sim.queues[Runner].size() == 1);

    s = sim.moveRobot(Runner);
    cout << "  Runner tried " << s.tried << ": " << s.reason << endl;
    ok &= check("Blocked move: stays and C3 stays at the front",
                s.blocked && s.at == Cell{2, 1} && *sim.queues[Runner].front() == Cell{2, 2});
    return ok;
}

// runs until delivered or failed and returns the printed trace
string runTrace(Simulation& sim, const Plans& plans)
{
    sim.start(plans);
    while (sim.stepTick() == ReplayResult::Running)
        ;
    ostringstream out;
    for (const TickLog& log : sim.history)
        sim.printTick(out, log);
    out << "Result: " << resultText(sim.result) << " on tick " << sim.tick << endl;
    return out.str();
}

// Task 3
bool testTick()
{
    Simulation sim;
    sim.load(trainingLevel());
    Plans plans = trainingPlan();
    bool ok = true;
    cout << "Task 3 - simulation ticks on the training plan" << endl;

    string first = runTrace(sim, plans);
    cout << first;
    ok &= check("training plan delivers on tick 4", sim.result == ReplayResult::Delivered && sim.tick == 4);

    sim.reset();
    ok &= check("reset restores tick 0 and the start positions",
                sim.tick == 0 && sim.history.empty() && sim.pos[Runner] == sim.level.runner && !sim.hasCore);
    ok &= check("reset keeps the editable plans", plans.runner.size() == 4);

    string second = runTrace(sim, plans);
    ok &= check("second run after reset gives the same trace", first == second);

    Plans nothing;
    runTrace(sim, nothing);
    ok &= check("empty plans fail after tick 12", sim.result == ReplayResult::Failed && sim.tick == tickLimit);
    return ok;
}

// Engineer goes to B2, waits, then returns to A2
Plans fixedPlan(int engineerWaits)
{
    Level level = trainingLevel();
    Plans plans;
    string error;
    addRoute(level, plans, Engineer, {1, 1}, error);
    for (int i = 0; i < engineerWaits; i++)
        addWait(plans, Engineer);
    addRoute(level, plans, Engineer, {1, 0}, error);
    addRoute(level, plans, Scout, {3, 1}, error);
    addRoute(level, plans, Runner, {2, 4}, error);
    return plans;
}

int firstBlockedTick(const Simulation& sim)
{
    for (const TickLog& log : sim.history)
        for (int r = 0; r < 3; r++)
            if (log.robots[r].blocked)
                return log.tick;
    return -1;
}

// Task 4
bool testFixedMission()
{
    Simulation sim;
    sim.load(trainingLevel());
    bool ok = true;

    cout << "=== Successful plan ===" << endl;
    Plans plans = fixedPlan(2);
    for (int r = 0; r < 3; r++)
        cout << "  " << robotName((Robot)r) << ": " << planText(commandsOf(plans, (Robot)r)) << endl;
    cout << runTrace(sim, plans);
    ok &= check("expected: delivered on tick 4", sim.result == ReplayResult::Delivered && sim.tick == 4);

    cout << endl << "=== Broken plan (both Engineer waits removed) ===" << endl;
    cout << "  Prediction: first block on tick 2, Runner keeps C3 at the front" << endl;
    plans = fixedPlan(0);
    cout << "  Engineer: " << planText(plans.engineer) << endl;
    cout << runTrace(sim, plans);
    bool frontIsC3 = !sim.queues[Runner].empty() && *sim.queues[Runner].front() == Cell{2, 2};
    cout << "  Observed: first block on tick " << firstBlockedTick(sim) << ", Runner front "
         << (sim.queues[Runner].empty() ? "-" : commandText(sim.queues[Runner].front())) << endl;
    ok &= check("first blocked tick is 2 and C3 stays at the front", firstBlockedTick(sim) == 2 && frontIsC3);
    ok &= check("broken plan fails after tick 12", sim.result == ReplayResult::Failed);

    cout << endl << "=== Repaired plan (fewest Engineer waits) ===" << endl;
    int waits = 0;
    while (true)
    {
        runTrace(sim, fixedPlan(waits));
        cout << "  " << waits << " wait(s): " << resultText(sim.result) << " on tick " << sim.tick << endl;
        if (sim.result == ReplayResult::Delivered)
            break;
        waits++;
    }
    plans = fixedPlan(waits);
    cout << "  Engineer: " << planText(plans.engineer) << endl;
    cout << runTrace(sim, plans);
    ok &= check("one Engineer wait is the minimum", waits == 1);

    cout << endl << "=== Additional checks ===" << endl;
    plans = fixedPlan(2);
    clearPlan(plans, Scout);
    runTrace(sim, plans);
    bool cartBlock = sim.history.size() >= 4 && sim.history[3].robots[Runner].reason == "occupied by cart";
    cout << "  Clear Scout plan: " << resultText(sim.result) << " on tick " << sim.tick << endl;
    ok &= check("expected: cart blocks E3 on tick 4, Runner wins on tick 5",
                cartBlock && sim.result == ReplayResult::Delivered && sim.tick == 5);

    plans = fixedPlan(2);
    plans.scout.insert(plans.scout.begin(), nullopt);
    runTrace(sim, plans);
    cout << "  Delay Scout by one tick: cart " << sim.history[1].cart << ", " << resultText(sim.result)
         << " on tick " << sim.tick << endl;
    ok &= check("expected: cart frozen on E3, no delivery before the deadline",
                sim.cart == Cell{2, 4} && sim.result == ReplayResult::Failed);

    plans = fixedPlan(2);
    vector<Plans::Command> before = plans.runner;
    string error;
    bool added = addRoute(trainingLevel(), plans, Runner, {1, 2}, error);
    cout << "  Append waypoint C2: " << (added ? "added" : "rejected, " + error) << endl;
    ok &= check("expected: wall rejected, existing commands intact", !added && plans.runner == before);

    plans = fixedPlan(2);
    string first = runTrace(sim, plans);
    sim.reset();
    string second = runTrace(sim, plans);
    cout << "  Reset and repeat: " << (first == second ? "same events and outcome" : "different") << endl;
    ok &= check("expected: both runs identical", first == second);

    cout << (ok ? "All Task 4 checks passed" : "Some Task 4 checks failed") << endl;
    return ok;
}

// E S R robots, P plate, G gate, W switch, C core, X exit, K cart parking
void printLevel(const Level& level)
{
    vector<string> rows = level.terrain;
    rows[level.plate.row][level.plate.col] = 'P';
    rows[level.gate.row][level.gate.col] = 'G';
    rows[level.switchTile.row][level.switchTile.col] = 'W';
    rows[level.core.row][level.core.col] = 'C';
    rows[level.exit.row][level.exit.col] = 'X';
    rows[level.cartParking.row][level.cartParking.col] = 'K';
    rows[level.engineer.row][level.engineer.col] = 'E';
    rows[level.scout.row][level.scout.col] = 'S';
    rows[level.runner.row][level.runner.col] = 'R';
    for (string row : rows)
        cout << "  " << row << endl;
}

bool sameMission(const Mission& a, const Mission& b)
{
    return a.ok == b.ok && a.attempt == b.attempt && a.level.terrain == b.level.terrain &&
           a.level.engineer == b.level.engineer && a.level.scout == b.level.scout &&
           a.level.runner == b.level.runner && a.level.plate == b.level.plate &&
           a.level.gate == b.level.gate && a.level.switchTile == b.level.switchTile &&
           a.level.core == b.level.core && a.level.exit == b.level.exit &&
           a.level.cartParking == b.level.cartParking && a.plans.engineer == b.plans.engineer &&
           a.plans.scout == b.plans.scout && a.plans.runner == b.plans.runner;
}

// Task 6
bool testGenerate(unsigned int seed, bool forceReject)
{
    cout << "Task 6 - generate mission, seed " << seed << (forceReject ? " (forced rejection)" : "") << endl;
    Mission m = generateMission(seed, forceReject);
    for (string line : m.log)
        cout << "  " << line << endl;

    if (!m.ok)
    {
        cout << "Generation failed after " << m.attempt << " attempts, loading the fixed map instead" << endl;
        Simulation sim;
        sim.load(trainingLevel());
        runTrace(sim, trainingPlan());
        cout << "Fixed map still runs: " << resultText(sim.result) << " on tick " << sim.tick << endl;
        return forceReject && sim.result == ReplayResult::Delivered;
    }

    cout << "Seed " << m.seed << " accepted on attempt " << m.attempt << endl;
    printLevel(m.level);
    for (int r = 0; r < 3; r++)
        cout << "  " << robotName((Robot)r) << ": " << planText(commandsOf(m.plans, (Robot)r)) << endl;

    Simulation sim;
    sim.load(m.level);
    cout << runTrace(sim, m.plans);

    bool ok = check("winning replay delivers by tick 12", sim.result == ReplayResult::Delivered && sim.tick <= tickLimit);
    ok &= check("core unreachable with the gate closed", !contains(reachableCells(m.level, m.level.runner, true), m.level.core));
    ok &= check("same seed gives the same mission", sameMission(m, generateMission(seed)));
    return ok;
}

int main(int argc, char** argv)
{
    string mode = argc > 1 ? argv[1] : "bfs";
    if (mode == "bfs")
        return testRouting() ? 0 : 1;
    if (mode == "plan")
        return testPlanner() && testQueues() ? 0 : 1;
    if (mode == "trace")
        return testTick() ? 0 : 1;
    if (mode == "task4")
        return testFixedMission() ? 0 : 1;
    if (mode == "generate")
    {
        unsigned int seed;
        if (argc > 2)
            seed = stoul(argv[2]);
        else
        {
            cout << "Enter seed: ";
            cin >> seed;
        }
        bool reject = argc > 3 && string(argv[3]) == "--reject";
        return testGenerate(seed, reject) ? 0 : 1;
    }
    if (mode == "maze")
    {
        unsigned int seed;
        if (argc > 2)
            seed = stoul(argv[2]);
        else
        {
            cout << "Enter seed: ";
            cin >> seed;
        }
        return testMaze(seed) ? 0 : 1;
    }

    cout << "Usage: relay_console bfs | plan | trace | task4 | maze [seed] | generate [seed] [--reject]" << endl;
    return 1;
}
