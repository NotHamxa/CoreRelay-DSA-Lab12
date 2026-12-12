#pragma once
#include "board.hpp"
#include <random>
#include <string>
#include <vector>

namespace relay {

const int mazeSize = 7;

struct Maze
{
    std::vector<std::string> terrain;
    int rooms = 0;      // visited rooms, should be 9
    int passages = 0;   // carved walls between rooms, should be 8
    int floorTiles = 0; // floor reachable by BFS, should be 17
};

bool mazeOk(const Maze& m);
std::vector<Cell> mazeRooms();  // cells with odd row and odd col
Maze carveMaze(std::mt19937& rng);

}
