#include "storage.h"

#include <cmath>

#include "types.h"



using namespace Compute;



Storage::Storage(const Params& params, vk::PhysicalDevice& physicalDevice, Device& device) :
    physicalDevice(physicalDevice),
    device(device),
    settings(initSettings(params)),
    variablesShared(initVariablesShader(params)),
    variables(initVariables(params)),
    simulationsStates(initSimulationsStates(params)),
    recordings(initRecordings(params)),
    freeIndexes(initFreeIndexes(params)),
    indexQueue(initIndexQueue(params)),
    staging(initStaging())
{ }

void Storage::destroy() {
    device.device.unmapMemory(staging.memory);
    device.device.destroyBuffer(staging.buffer);
    device.device.freeMemory(staging.memory);

    releaseSSBOBuffer(variablesShared);
    releaseSSBOBuffer(variables);
    releaseSSBOBuffer(simulationsStates);
    releaseSSBOBuffer(recordings);
    releaseSSBOBuffer(freeIndexes);
    releaseSSBOBuffer(indexQueue);
}

Storage::SSBOBuffer Storage::initVariablesShader(const Params &params) {
    return createSSBOBuffer(sizeof(VariablesShared), vk::BufferUsageFlagBits::eTransferSrc | vk::BufferUsageFlagBits::eTransferDst | vk::BufferUsageFlagBits::eStorageBuffer);
}

Storage::SSBOBuffer Storage::initVariables(const Params &params) {
    return createSSBOBuffer(sizeof(Variables), vk::BufferUsageFlagBits::eTransferSrc | vk::BufferUsageFlagBits::eTransferDst | vk::BufferUsageFlagBits::eStorageBuffer);
}

Storage::SSBOBuffer Storage::initSimulationsStates(const Params &params) {
    const vk::DeviceSize size = static_cast<vk::DeviceSize>(settings.groupSize * settings.dispatchCount) * sizeof(SimState);
    return createSSBOBuffer(size, vk::BufferUsageFlagBits::eStorageBuffer);
}

Storage::SSBOBuffer Storage::initRecordings(const Params &params) {
    const vk::DeviceSize size = static_cast<vk::DeviceSize>(settings.recordsBufferSize) * std::ceil(params.duration / params.timeStep + 1.0f) * sizeof(Frame);
    return createSSBOBuffer(size, vk::BufferUsageFlagBits::eTransferSrc | vk::BufferUsageFlagBits::eStorageBuffer);
}

Storage::SSBOBuffer Storage::initFreeIndexes(const Params &params) {
    const vk::DeviceSize size = static_cast<vk::DeviceSize>(settings.recordsBufferSize) * sizeof(uint32_t);
    return createSSBOBuffer(size, vk::BufferUsageFlagBits::eTransferDst | vk::BufferUsageFlagBits::eStorageBuffer);
}

Storage::SSBOBuffer Storage::initIndexQueue(const Params &params) {
    const vk::DeviceSize size = static_cast<vk::DeviceSize>(settings.recordsBufferSize) * sizeof(uint32_t);
    return createSSBOBuffer(size, vk::BufferUsageFlagBits::eTransferSrc | vk::BufferUsageFlagBits::eStorageBuffer);
}

Storage::StagingBuffer Storage::initStaging() {
    const std::size_t initBytes =
        variables.size +
        simulationsStates.size +
        freeIndexes.size;

    const std::size_t iterBytes =
        freeIndexes.size +
        indexQueue.size +
        sizeof(uint32_t);

    const std::size_t recordBytes =
        recordings.size;

    auto size = static_cast<vk::DeviceSize>(std::max(std::max(initBytes, iterBytes), recordBytes));

    return createStageBuffer(
        size,
        vk::BufferUsageFlagBits::eTransferSrc | vk::BufferUsageFlagBits::eTransferDst
    );
}


Storage::SSBOBuffer Storage::createSSBOBuffer(uint32_t size, vk::BufferUsageFlags usageFlags) {
    SSBOBuffer output;

    output.size = size;

    vk::BufferCreateInfo bufferInfo{
        .size = output.size,
        .usage = usageFlags,
        .sharingMode = vk::SharingMode::eExclusive
    };

    output.buffer = device.device.createBuffer(bufferInfo);

    vk::MemoryRequirements memRequirements = device.device.getBufferMemoryRequirements(output.buffer);

    vk::MemoryAllocateInfo allocInfo{
        .allocationSize = memRequirements.size,
        .memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, vk::MemoryPropertyFlagBits::eDeviceLocal)
    };

    output.memory = device.device.allocateMemory(allocInfo);
    device.device.bindBufferMemory(output.buffer, output.memory, 0);

    return output;
}

Storage::StagingBuffer Storage::createStageBuffer(std::uint32_t size, vk::BufferUsageFlags usageFlags) {
    StagingBuffer output;

    output.size = size;

    vk::BufferCreateInfo bufferInfo{
        .size = size,
        .usage = usageFlags,
        .sharingMode = vk::SharingMode::eExclusive
    };

    output.buffer = device.device.createBuffer(bufferInfo);

    vk::MemoryRequirements memRequirements = device.device.getBufferMemoryRequirements(output.buffer);

    vk::MemoryAllocateInfo allocInfo{
        .allocationSize = memRequirements.size,
        .memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent)
    };

    output.memory = device.device.allocateMemory(allocInfo);
    device.device.bindBufferMemory(output.buffer, output.memory, 0);

    output.map = device.device.mapMemory(output.memory, 0, size);

    return output;
}

Storage::Settings Storage::initSettings(const Params &params) {
    Settings settings{};

    settings.stepsPerIteration = params.stepsPerExecution;
    settings.groupSize = device.subgroupProps.subgroupSize;

    const uint32_t targetGroupCount = 2048;
    settings.dispatchCount = std::min(
        targetGroupCount,
        device.limits.maxComputeWorkGroupCount[0]
    );
    settings.dispatchCount = std::min(
        settings.dispatchCount,
        params.simulationCountTotal / settings.groupSize + 1
    );

    settings.stepCount = static_cast<uint32_t>(std::llround(params.duration / params.timeStep)) + 1;
    settings.recordsBufferSize = std::min(settings.groupSize * settings.dispatchCount * 3, params.simulationCountTotal);

    return settings;
}

void Storage::releaseSSBOBuffer(SSBOBuffer &buf) {
    device.device.destroyBuffer(buf.buffer);
    device.device.freeMemory(buf.memory);
    buf.size = 0;
}

uint32_t Storage::findMemoryType(uint32_t typeFilter, vk::MemoryPropertyFlags properties) const {
    vk::PhysicalDeviceMemoryProperties memProperties = physicalDevice.getMemoryProperties();

    for (std::uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
        if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties) {
            return i;
        }
    }

    throw std::runtime_error("Failed to fine suitable memory type!");
}
