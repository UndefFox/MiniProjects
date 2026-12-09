#pragma once

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan.hpp>
#include <functional>



namespace Compute {
struct PushConstants {
    uint32_t completed;
};

struct VariablesShared {
    uint32_t nextRecordingIndex;
    uint32_t nextQueueIndex;
    uint32_t currentSeed;
};
struct Variables {
    uint32_t maxSteps;
    uint32_t maxCompleted;
    uint32_t recordingCount;
    uint32_t recordingLength;

    uint32_t initX;
    uint32_t initY;
    uint32_t initV;

    uint64_t stepSize;
};

struct alignas(16) Frame {
    uint32_t x;
    uint32_t y;
    uint32_t v;
    uint32_t padding;
};

struct SimState {
    uint64_t t;
    Frame lastFrame;
    uint32_t nextFrameIndex;
    uint32_t rngState;
    uint32_t recordIndex;
};

typedef std::function<void(std::span<std::span<const Frame>>)> batchCallback_t;
}