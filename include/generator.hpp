#pragma once
#include "maze.hpp"
#include "simulation.hpp"
#include <string>
#include <vector>

namespace relay {

const int maxAttempts = 100;

bool contains(const std::vector<Cell>& cells, Cell c);

struct Mission
{
    bool ok = false;
    unsigned int seed = 0;
    int attempt = 0;        // accepted attempt, or attempts used if it failed
    int deliveryTick = 0;
    Level level;
    Plans plans;            // winning replay
    std::vector<std::string> log;
};

// forceReject throws away every board, used to test the failure branch
Mission generateMission(unsigned int seed, bool forceReject = false);

}
