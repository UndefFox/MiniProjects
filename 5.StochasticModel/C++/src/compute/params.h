#pragma once

#include <cstdint>



namespace Compute {

struct Params {
    std::uint32_t simulationCountTotal;
    std::uint32_t seed;
    float timeStep;
    float duration;
    std::uint32_t initX;
    std::uint32_t initY;
    std::uint32_t initV;
    std::uint32_t stepsPerExecution;
};

}