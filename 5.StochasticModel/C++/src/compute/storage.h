#pragma once

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan.hpp>

#include "device.h"
#include "params.h"



namespace Compute {

class Storage {
private:
    struct Settings {
        uint32_t groupSize;
        uint32_t dispatchCount;
        uint32_t recordsBufferSize;
        uint32_t stepCount;
        uint32_t stepsPerIteration;
    };

    struct SSBOBuffer {
        vk::Buffer buffer;
        vk::DeviceMemory memory;
        std::size_t size;
    };

    struct StagingBuffer{
        vk::Buffer buffer;
        vk::DeviceMemory memory;
        std::size_t size;
        void* map;
    };


private:
    vk::PhysicalDevice& physicalDevice;
    Device& device;

public:
    Settings settings;

    SSBOBuffer variablesShared;
    SSBOBuffer variables;
    SSBOBuffer simulationsStates;
    SSBOBuffer recordings;
    SSBOBuffer freeIndexes;
    SSBOBuffer indexQueue;

    StagingBuffer staging;


public:
    Storage(const Params& params, vk::PhysicalDevice& physicalDevice, Device& device);
    void destroy();

private:
    Settings initSettings(const Params &params);
    SSBOBuffer initVariablesShader(const Params &params);
    SSBOBuffer initVariables(const Params &params);
    SSBOBuffer initSimulationsStates(const Params &params);
    SSBOBuffer initRecordings(const Params &params);
    SSBOBuffer initFreeIndexes(const Params &params);
    SSBOBuffer initIndexQueue(const Params &params);
    StagingBuffer initStaging();

    SSBOBuffer createSSBOBuffer(std::uint32_t size, vk::BufferUsageFlags usageFlags);
    StagingBuffer createStageBuffer(std::uint32_t size, vk::BufferUsageFlags usageFlags);
    void releaseSSBOBuffer(SSBOBuffer& buf);
    std::uint32_t findMemoryType(std::uint32_t typeFilter, vk::MemoryPropertyFlags properties) const;
};

}