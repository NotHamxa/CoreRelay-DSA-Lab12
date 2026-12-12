#include "board.hpp"
#include <algorithm>
#include <queue>
using namespace std;

namespace relay {

int numRows(const Level& level)
{
    return level.terrain.size();
}

int numCols(const Level& level)
{
    if (level.terrain.empty())
        return 0;
    return level.terrain[0].size();
}

bool inBounds(const Level& level, Cell c)
{
    return c.row >= 0 && c.row < numRows(level) && c.col >= 0 && c.col < numCols(level);
}

bool isFloor(const Level& level, Cell c)
{
    return inBounds(level, c) && level.terrain[c.row][c.col] != '#';
}

Tile tileAt(const Level& level, Cell c)
{
    if (!isFloor(level, c))
        return Tile::Wall;
    if (c == level.plate)
        return Tile::Plate;
    if (c == level.gate)
        return Tile::Gate;
    if (c == level.switchTile)
        return Tile::Switch;
    if (c == level.core)
        return Tile::Core;
    if (c == level.exit)
        return Tile::Exit;
    if (c == level.cartParking)
        return Tile::Parking;
    return Tile::Floor;
}

string cellName(Cell c)
{
    return string(1, (char)('A' + c.col)) + to_string(c.row + 1);
}

void bfs(const Level& level, Cell start, bool blockGate,
         vector<vector<int>>& dist, vector<vector<Cell>>& parent)
{
    int rows = numRows(level), cols = numCols(level);
    dist.assign(rows, vector<int>(cols, -1));
    parent.assign(rows, vector<Cell>(cols, start));
    if (!isFloor(level, start))
        return;

    queue<Cell> q;
    dist[start.row][start.col] = 0;  // mark visited when enqueued
    q.push(start);
    while (!q.empty())
    {
        Cell cur = q.front();
        q.pop();
        for (int d = 0; d < 4; d++)
        {
            Cell next = {cur.row + dRow[d], cur.col + dCol[d]};
            if (!isFloor(level, next) || dist[next.row][next.col] != -1)
                continue;
            if (blockGate && next == level.gate)
                continue;
            dist[next.row][next.col] = dist[cur.row][cur.col] + 1;
            parent[next.row][next.col] = cur;
            q.push(next);
        }
    }
}

vector<Cell> reachableCells(const Level& level, Cell start, bool blockGate)
{
    vector<vector<int>> dist;
    vector<vector<Cell>> parent;
    bfs(level, start, blockGate, dist, parent);

    vector<Cell> cells;
    for (int r = 0; r < numRows(level); r++)
        for (int c = 0; c < numCols(level); c++)
            if (dist[r][c] != -1)
                cells.push_back({r, c});
    return cells;
}

vector<Cell> buildRoute(const vector<vector<Cell>>& parent, Cell start, Cell goal)
{
    vector<Cell> route;
    Cell at = goal;
    while (!(at == start))
    {
        route.push_back(at);
        at = parent[at.row][at.col];
    }
    reverse(route.begin(), route.end());
    return route;
}

bool findPath(const Level& level, Cell start, Cell goal, vector<Cell>& route, bool blockGate)
{
    if (!isFloor(level, start) || !isFloor(level, goal))
        return false;

    vector<vector<int>> dist;
    vector<vector<Cell>> parent;
    bfs(level, start, blockGate, dist, parent);
    if (dist[goal.row][goal.col] == -1)
        return false;

    route = buildRoute(parent, start, goal);
    return true;
}

}
