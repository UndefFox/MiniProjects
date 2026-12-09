#include "computepass.h"

#include <numeric>

#include "parser/binary.hpp"
#include "globals/globals.h"
#include "types.h"



using namespace Compute;

void ComputePass::ShaderLoader::process(std::span<std::byte> data) {
    result.resize(data.size() / sizeof(std::uint32_t));
    std::memcpy(result.data(), data.data(), data.size());
}

ComputePass::ComputePass(Params& params, Device& device, Storage& storage) :
    device(device),
    params(params),
    storage(storage),
    computeLayout(initComputeLayout()),
    descriptorPool(initDescriptorPool()),
    computeSet(initComputeSet()),
    pipelineLayout(initPipelineLayout()),
    computePipeline(initComputePipeline())
{
    updateDescriptorSets();
}

void ComputePass::execute(batchCallback_t &batchCallback) {
    initBuffers();

    ExecutionState state {
        .completedCount = 0,
        .lastCompleteCount = 0,
        .stillRunning = 0,
        .fence = device.device.createFence({
            .flags = vk::FenceCreateFlagBits::eSignaled
        })
    };

    while (state.completedCount != params.simulationCountTotal) {
        getCurrentState(state);
        updateBuffers(state);
        loadBatch(state);
        runBatchAsync(state);
        processBatch(state, batchCallback);
    }

    device.device.destroyFence(state.fence);
}

void ComputePass::destroy() {
    device.device.destroyPipeline(computePipeline);
    device.device.destroyPipelineLayout(pipelineLayout);
    device.device.destroyDescriptorPool(descriptorPool);
    device.device.destroyDescriptorSetLayout(computeLayout);
}

vk::DescriptorSetLayout ComputePass::initComputeLayout() {
    const std::array<vk::DescriptorSetLayoutBinding, 6> bindings{
        vk::DescriptorSetLayoutBinding{
            .binding = 0,
            .descriptorType = vk::DescriptorType::eStorageBuffer,
            .descriptorCount = 1,
            .stageFlags = vk::ShaderStageFlagBits::eCompute,
            .pImmutableSamplers = nullptr
        },
        vk::DescriptorSetLayoutBinding{
            .binding = 1,
            .descriptorType = vk::DescriptorType::eStorageBuffer,
            .descriptorCount = 1,
            .stageFlags = vk::ShaderStageFlagBits::eCompute,
            .pImmutableSamplers = nullptr
        },
        vk::DescriptorSetLayoutBinding{
            .binding = 2,
            .descriptorType = vk::DescriptorType::eStorageBuffer,
            .descriptorCount = 1,
            .stageFlags = vk::ShaderStageFlagBits::eCompute,
            .pImmutableSamplers = nullptr
        },
        vk::DescriptorSetLayoutBinding{
            .binding = 3,
            .descriptorType = vk::DescriptorType::eStorageBuffer,
            .descriptorCount = 1,
            .stageFlags = vk::ShaderStageFlagBits::eCompute,
            .pImmutableSamplers = nullptr
        },
        vk::DescriptorSetLayoutBinding{
            .binding = 4,
            .descriptorType = vk::DescriptorType::eStorageBuffer,
            .descriptorCount = 1,
            .stageFlags = vk::ShaderStageFlagBits::eCompute,
            .pImmutableSamplers = nullptr
        },
        vk::DescriptorSetLayoutBinding{
            .binding = 5,
            .descriptorType = vk::DescriptorType::eStorageBuffer,
            .descriptorCount = 1,
            .stageFlags = vk::ShaderStageFlagBits::eCompute,
            .pImmutableSamplers = nullptr
        },
    };

    vk::DescriptorSetLayoutCreateInfo layoutCreateInfo{
        .bindingCount = static_cast<uint32_t>(bindings.size()),
        .pBindings = bindings.data()
    };

    return device.device.createDescriptorSetLayout(layoutCreateInfo);
}

vk::DescriptorPool ComputePass::initDescriptorPool() {
    const std::array<vk::DescriptorPoolSize, 1> poolSizes{
        vk::DescriptorPoolSize{
            .type = vk::DescriptorType::eStorageBuffer,
            .descriptorCount = 6
        }
    };

    vk::DescriptorPoolCreateInfo descriptorPoolInfo{
        .maxSets = 1,
        .poolSizeCount = static_cast<uint32_t>(poolSizes.size()),
        .pPoolSizes = poolSizes.data()
    };

    return device.device.createDescriptorPool(descriptorPoolInfo);
}

vk::DescriptorSet ComputePass::initComputeSet() {
    vk::DescriptorSetAllocateInfo descriptorAllocInfo{
        .descriptorPool = descriptorPool,
        .descriptorSetCount = 1,
        .pSetLayouts = &computeLayout
    };

    return device.device.allocateDescriptorSets(descriptorAllocInfo)[0];
}

vk::PipelineLayout ComputePass::initPipelineLayout() {
    const std::array<vk::DescriptorSetLayout, 1> setsLayouts {
        computeLayout
    };

    const std::array<vk::PushConstantRange, 1> pushConstatns {
        vk::PushConstantRange {
            .stageFlags = vk::ShaderStageFlagBits::eCompute,
            .offset = 0,
            .size = static_cast<uint32_t>(sizeof(PushConstants))
        }
    };

    vk::PipelineLayoutCreateInfo pipelineLayoutInfo{
        .setLayoutCount = setsLayouts.size(),
        .pSetLayouts = setsLayouts.data(),
        .pushConstantRangeCount = pushConstatns.size(),
        .pPushConstantRanges = pushConstatns.data()
    };

    return device.device.createPipelineLayout(pipelineLayoutInfo);
}

vk::Pipeline ComputePass::initComputePipeline() {
    auto computeShaderModule = loadModule(rootDirectory.path + "/data/shaders/model.comp.spv");

    vk::SpecializationMapEntry mapEntry = {};
    mapEntry.constantID = 0;
    mapEntry.offset = 0;
    mapEntry.size = sizeof(uint32_t);

    vk::SpecializationInfo specializationInfo = {};
    specializationInfo.mapEntryCount = 1;
    specializationInfo.pMapEntries = &mapEntry;
    specializationInfo.dataSize = sizeof(storage.settings.groupSize);
    specializationInfo.pData = &storage.settings.groupSize;

    vk::PipelineShaderStageCreateInfo shaderStageCreateInfo = {};
    shaderStageCreateInfo.stage = vk::ShaderStageFlagBits::eCompute;
    shaderStageCreateInfo.module = computeShaderModule;
    shaderStageCreateInfo.pSpecializationInfo = &specializationInfo;
    shaderStageCreateInfo.pName = "main";

    vk::ComputePipelineCreateInfo pipelineCreateInfo = {};
    pipelineCreateInfo.stage = shaderStageCreateInfo;
    pipelineCreateInfo.layout = pipelineLayout;

    vk::Pipeline buff;

    if (vk::Result::eSuccess != device.device.createComputePipelines(vk::PipelineCache(), 1, &pipelineCreateInfo, nullptr, &buff)) {
        throw std::runtime_error("Couldn't create compute pipeline");
    }

    device.device.destroyShaderModule(computeShaderModule);

    return buff;
}

vk::ShaderModule ComputePass::loadModule(const std::string &filePath) {
    std::vector<std::uint32_t> code = Parser::Binary::read<ShaderLoader>(filePath);

    vk::ShaderModuleCreateInfo createInfo{
        .codeSize = code.size() * sizeof(std::uint32_t),
        .pCode = code.data()
    };

    return device.device.createShaderModule(createInfo);
}


void ComputePass::updateDescriptorSets() {
    const std::array<vk::DescriptorBufferInfo, 6> bufferInfos{
        vk::DescriptorBufferInfo{
            .buffer = storage.variablesShared.buffer,
            .offset = 0,
            .range = storage.variablesShared.size
        },
        vk::DescriptorBufferInfo{
            .buffer = storage.variables.buffer,
            .offset = 0,
            .range = storage.variables.size
        },
        vk::DescriptorBufferInfo{
            .buffer = storage.simulationsStates.buffer,
            .offset = 0,
            .range = storage.simulationsStates.size
        },
        vk::DescriptorBufferInfo{
            .buffer = storage.recordings.buffer,
            .offset = 0,
            .range = storage.recordings.size
        },
        vk::DescriptorBufferInfo{
            .buffer = storage.freeIndexes.buffer,
            .offset = 0,
            .range = storage.freeIndexes.size
        },
        vk::DescriptorBufferInfo{
            .buffer = storage.indexQueue.buffer,
            .offset = 0,
            .range = storage.indexQueue.size
        }
    };

    std::array<vk::WriteDescriptorSet, 6> writeSets{};
    for (uint32_t i = 0; i < writeSets.size(); ++i) {
        writeSets[i] = vk::WriteDescriptorSet{
            .dstSet = computeSet,
            .dstBinding = i,
            .dstArrayElement = 0,
            .descriptorCount = 1,
            .descriptorType = vk::DescriptorType::eStorageBuffer,
            .pBufferInfo = &bufferInfos[i]
        };
    }

    device.device.updateDescriptorSets(writeSets, {});
}

void ComputePass::initBuffers() {
    // --- Init values
    const VariablesShared varsShared {
        .nextRecordingIndex = 0,
        .nextQueueIndex     = 0,
        .currentSeed        = params.seed
    };

    const Variables vars {
        .maxSteps           = storage.settings.stepsPerIteration,
        .maxCompleted       = params.simulationCountTotal,
        .recordingCount     = storage.settings.recordsBufferSize,
        .recordingLength    = storage.settings.stepCount,

        .initX              = static_cast<uint32_t>(params.initX),
        .initY              = static_cast<uint32_t>(params.initY),
        .initV              = static_cast<uint32_t>(params.initV),

        .stepSize           = static_cast<uint64_t>((double)params.timeStep * 1e19)
    };

    std::vector<uint32_t> freeIdx(storage.settings.recordsBufferSize);
    std::iota(freeIdx.begin(), freeIdx.end(), 0u);


    // --- Calculate position in buffer
    const vk::DeviceSize varsSharedSize = sizeof(VariablesShared);
    const vk::DeviceSize varsSharedOffset = 0;

    const vk::DeviceSize varsSize = sizeof(Variables);
    const vk::DeviceSize varsOffset = varsSharedSize + varsSharedOffset;

    const vk::DeviceSize freeIdxSize = freeIdx.size() * sizeof(uint32_t);
    const vk::DeviceSize freeIdxOffset = varsSize + varsOffset;


    // --- Copy into buffer
    auto* base = static_cast<std::byte*>(storage.staging.map);
    std::memcpy(base + varsSharedOffset, &varsShared, varsSharedSize);
    std::memcpy(base + varsOffset, &vars, varsSize);
    std::memcpy(base + freeIdxOffset, freeIdx.data(), freeIdxSize);


    // --- Copy to GPU
    vk::CommandBuffer cmd = device.compute.buffer;
    cmd.reset();
    cmd.begin(vk::CommandBufferBeginInfo{
        .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit
    });

    vk::BufferCopy2 varsSharedRegion{
        .srcOffset = varsSharedOffset,
        .dstOffset = 0,
        .size = varsSharedSize
    };
    vk::CopyBufferInfo2 varsSharedCopy{
        .srcBuffer = storage.staging.buffer,
        .dstBuffer = storage.variablesShared.buffer,
    };
    varsSharedCopy.setRegions(varsSharedRegion);
    cmd.copyBuffer2(varsSharedCopy);

    vk::BufferCopy2 varsRegion{
        .srcOffset = varsOffset,
        .dstOffset = 0,
        .size = varsSize
    };
    vk::CopyBufferInfo2 varsCopy{
        .srcBuffer = storage.staging.buffer,
        .dstBuffer = storage.variables.buffer,
    };
    varsCopy.setRegions(varsRegion);
    cmd.copyBuffer2(varsCopy);

    vk::BufferCopy2 freeIndexesRegion{
        .srcOffset = freeIdxOffset,
        .dstOffset = 0,
        .size = freeIdxSize
    };
    vk::CopyBufferInfo2 freeIndexesCopy{
        .srcBuffer = storage.staging.buffer,
        .dstBuffer = storage.freeIndexes.buffer,
    };
    freeIndexesCopy.setRegions(freeIndexesRegion);
    cmd.copyBuffer2(freeIndexesCopy);

    cmd.fillBuffer(storage.simulationsStates.buffer, 0, storage.simulationsStates.size, 0xFFFFFFFFu);

    vk::MemoryBarrier2 memBarrier{
        .srcStageMask = vk::PipelineStageFlagBits2::eTransfer,
        .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,
        .dstStageMask = vk::PipelineStageFlagBits2::eComputeShader,
        .dstAccessMask = vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite
    };
    vk::DependencyInfo depInfo{};
    depInfo.setMemoryBarriers(memBarrier);
    cmd.pipelineBarrier2(depInfo);

    cmd.end();

    vk::Fence fence = device.device.createFence({});
    submit(fence);
    waitForCompletion(fence);
    device.device.destroyFence(fence);
}

void ComputePass::runBatchAsync(ExecutionState& state) {
    const PushConstants push{
        .completed = state.completedCount,
    };

    vk::CommandBuffer cmd = device.compute.buffer;
    cmd.reset();
    cmd.begin(vk::CommandBufferBeginInfo{
        .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit
    });

    cmd.bindPipeline(vk::PipelineBindPoint::eCompute, computePipeline);
    cmd.bindDescriptorSets(vk::PipelineBindPoint::eCompute, pipelineLayout, 0, computeSet, {});
    cmd.pushConstants(pipelineLayout, vk::ShaderStageFlagBits::eCompute, 0,
                      static_cast<uint32_t>(sizeof(push)), &push);
    cmd.dispatch(storage.settings.dispatchCount, 1, 1);

    cmd.end();

    submit(state.fence);
}

void ComputePass::getCurrentState(ExecutionState &state) {
    waitForCompletion(state.fence);

    // --- Init values
    VariablesShared varsShared;
    std::vector<uint32_t> idxQueue;


    // --- Calculate position in buffer
    const vk::DeviceSize varsSharedSize = sizeof(VariablesShared);
    const vk::DeviceSize varsSharedOffset = 0;

    const vk::DeviceSize idxQueueSize = storage.settings.recordsBufferSize * sizeof(uint32_t);
    const vk::DeviceSize idxQueueOffset = varsSharedSize + varsSharedOffset;


    // --- Copy to Staging buffer
    vk::CommandBuffer cmd = device.compute.buffer;
    cmd.reset();
    cmd.begin(vk::CommandBufferBeginInfo{
        .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit
    });

    vk::MemoryBarrier2 memBarrier{
        .srcStageMask = vk::PipelineStageFlagBits2::eComputeShader,
        .srcAccessMask = vk::AccessFlagBits2::eShaderWrite,
        .dstStageMask = vk::PipelineStageFlagBits2::eTransfer,
        .dstAccessMask = vk::AccessFlagBits2::eTransferRead
    };
    vk::DependencyInfo depInfo{};
    depInfo.setMemoryBarriers(memBarrier);
    cmd.pipelineBarrier2(depInfo);

    vk::BufferCopy2 varsSharedRegion{
        .srcOffset = 0,
        .dstOffset = varsSharedOffset,
        .size = varsSharedSize
    };
    vk::CopyBufferInfo2 varsSharedCopy{
        .srcBuffer = storage.variablesShared.buffer,
        .dstBuffer = storage.staging.buffer,
    };
    varsSharedCopy.setRegions(varsSharedRegion);
    cmd.copyBuffer2(varsSharedCopy);

    vk::BufferCopy2 idxQueueRegion{
        .srcOffset = 0,
        .dstOffset = idxQueueOffset,
        .size = idxQueueSize
    };
    vk::CopyBufferInfo2 idxQueueCopy{
        .srcBuffer = storage.indexQueue.buffer,
        .dstBuffer = storage.staging.buffer,
    };
    idxQueueCopy.setRegions(idxQueueRegion);
    cmd.copyBuffer2(idxQueueCopy);

    cmd.end();
    submit(state.fence);
    waitForCompletion(state.fence);


    // --- Copy to CPU
    const auto* base = static_cast<const std::byte*>(storage.staging.map);

    std::memcpy(&varsShared, base + varsSharedOffset, varsSharedSize);

    const auto idxP = reinterpret_cast<const uint32_t*>(base + idxQueueOffset);
    idxQueue = std::vector(idxP, idxP + varsShared.nextQueueIndex);


    // --- Update state
    state.finished = std::move(idxQueue);
    state.lastCompleteCount = varsShared.nextQueueIndex;
    state.completedCount += state.lastCompleteCount;
    state.stillRunning = varsShared.nextRecordingIndex > varsShared.nextQueueIndex
        ? varsShared.nextRecordingIndex - varsShared.nextQueueIndex : 0;
}

void ComputePass::updateBuffers(ExecutionState& state) {
    if (state.lastCompleteCount == 0) return;

    // --- Calculate offsets
    const vk::DeviceSize idxLength = static_cast<vk::DeviceSize>(state.lastCompleteCount) * sizeof(uint32_t);
    const vk::DeviceSize idxOffset = static_cast<vk::DeviceSize>(state.stillRunning) * sizeof(uint32_t);


    // --- Copy and set data
    vk::CommandBuffer cmd = device.compute.buffer;
    cmd.reset();
    cmd.begin(vk::CommandBufferBeginInfo{
        .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit
    });

    vk::BufferCopy2 idxRegion{
        .srcOffset = 0,
        .dstOffset = idxOffset,
        .size = idxLength
    };
    vk::CopyBufferInfo2 idxCopy{
        .srcBuffer = storage.indexQueue.buffer,
        .dstBuffer = storage.freeIndexes.buffer,
    };
    idxCopy.setRegions(idxRegion);
    cmd.copyBuffer2(idxCopy);

    cmd.updateBuffer(
        storage.variablesShared.buffer,
        offsetof(VariablesShared, nextRecordingIndex),
        sizeof(state.stillRunning),
        &state.stillRunning
    );

    cmd.fillBuffer(
        storage.variablesShared.buffer,
        offsetof(VariablesShared, nextQueueIndex),
        sizeof(uint32_t),
        0u
    );

    vk::MemoryBarrier2 memBarrier{
        .srcStageMask = vk::PipelineStageFlagBits2::eTransfer,
        .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,
        .dstStageMask = vk::PipelineStageFlagBits2::eComputeShader,
        .dstAccessMask = vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite
    };
    vk::DependencyInfo depInfo{};
    depInfo.setMemoryBarriers(memBarrier);
    cmd.pipelineBarrier2(depInfo);

    submit(state.fence);
    waitForCompletion(state.fence);
}

void ComputePass::loadBatch(ExecutionState &state) {
    if (state.lastCompleteCount == 0) return;

    const vk::DeviceSize recBytes = storage.settings.stepCount * sizeof(Frame);

    vk::CommandBuffer cmd = device.compute.buffer;
    cmd.reset();
    cmd.begin(vk::CommandBufferBeginInfo{
        .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit
    });

    std::vector<vk::BufferCopy2> regions;
    regions.reserve(state.lastCompleteCount);
    for (uint32_t k = 0; k < state.lastCompleteCount; ++k) {
        regions.emplace_back(vk::BufferCopy2{
            .srcOffset = static_cast<vk::DeviceSize>(state.finished[k]) * recBytes,
            .dstOffset = static_cast<vk::DeviceSize>(k) * recBytes,
            .size = recBytes
        });
    }

    cmd.reset();
    cmd.begin(vk::CommandBufferBeginInfo{
        .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit
    });

    vk::MemoryBarrier2 memBarrier{
        .srcStageMask = vk::PipelineStageFlagBits2::eComputeShader,
        .srcAccessMask = vk::AccessFlagBits2::eShaderWrite,
        .dstStageMask = vk::PipelineStageFlagBits2::eTransfer,
        .dstAccessMask = vk::AccessFlagBits2::eTransferRead
    };
    vk::DependencyInfo depInfo{};
    depInfo.setMemoryBarriers(memBarrier);
    cmd.pipelineBarrier2(depInfo);

    vk::CopyBufferInfo2 varsCopy{
        .srcBuffer = storage.recordings.buffer,
        .dstBuffer = storage.staging.buffer,
    };
    varsCopy.setRegions(regions);
    cmd.copyBuffer2(varsCopy);

    cmd.end();
    submit(state.fence);
    waitForCompletion(state.fence);
}

void ComputePass::processBatch(const ExecutionState& state, batchCallback_t& batchCallback) {
    const vk::DeviceSize recBytes = storage.settings.stepCount * sizeof(Frame);
    const auto* base = static_cast<const std::byte*>(storage.staging.map);

    std::vector<std::span<const Frame>> buffer;
    buffer.reserve(state.lastCompleteCount);

    for (uint32_t k = 0; k < state.lastCompleteCount; ++k) {
        const auto* frames = reinterpret_cast<const Frame*>(base + k * recBytes);
        const auto* framesEnd = frames + storage.settings.stepCount - 1;

        buffer.emplace_back(frames, framesEnd);
    }

    batchCallback(buffer);
}

void ComputePass::submit(vk::Fence& fence) {
    vk::CommandBufferSubmitInfo cmdBufferInfo{
        .commandBuffer = device.compute.buffer
    };

    vk::SubmitInfo2 submitInfo{
        .commandBufferInfoCount = 1,
        .pCommandBufferInfos = &cmdBufferInfo
    };

    device.compute.queue.submit2(submitInfo, fence);
}

void ComputePass::waitForCompletion(vk::Fence &fence) {
    const vk::Result waitResult = device.device.waitForFences(fence, VK_TRUE, UINT64_MAX);
    if (waitResult != vk::Result::eSuccess) {
        throw std::runtime_error("fence wait failed");
    }

    device.device.resetFences(fence);
}
