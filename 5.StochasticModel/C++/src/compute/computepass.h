#pragma once

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan.hpp>

#include "device.h"
#include "params.h"
#include "storage.h"
#include "types.h"



namespace Compute {

class ComputePass {
private:
    struct ShaderLoader {
        void process(std::span<std::byte> data);

        std::vector<std::uint32_t> result;
    };

    struct ExecutionState {
        uint32_t completedCount;
        uint32_t lastCompleteCount;
        uint32_t stillRunning;
        std::vector<uint32_t> finished;
        vk::Fence fence;
    };


private:
    Params& params;
    Device& device;
    Storage& storage;

    vk::DescriptorSetLayout computeLayout;
    vk::DescriptorPool descriptorPool;
    vk::DescriptorSet computeSet;

    vk::PipelineLayout pipelineLayout;
    vk::Pipeline computePipeline;


public:
    ComputePass(Params& params, Device& device, Storage& storage);

    void execute(batchCallback_t& batchCallback);
    void destroy();

private:
    vk::DescriptorSetLayout initComputeLayout();
    vk::DescriptorPool initDescriptorPool();
    vk::DescriptorSet initComputeSet();
    vk::PipelineLayout initPipelineLayout();
    vk::Pipeline initComputePipeline();

    vk::ShaderModule loadModule(const std::string& filePath);

    void updateDescriptorSets();

    /**
     * @brief Step 0: resets all buffers into the initial state before running
     * any simulations.
     */
    void initBuffers();
    /**
     * @brief Step 1: reads the current state of simulation.
     */
    void getCurrentState(ExecutionState& state);
    /**
     * @brief Step 2: updates the state of buffers on GPU and sets them up for
     * the next batch.
     */
    void updateBuffers(ExecutionState& state);
    /**
     * @brief loadBatch Loads done recordings to process them on step 5.
     */
    void loadBatch(ExecutionState& state);
    /**
     * @brief Step 4: runs the simulation. If called async, buffers must not be
     * accessed while the simulation is still going.
     */
    void runBatchAsync(ExecutionState& state);
    /**
     * @brief Step 5: performs all the processing of the simulation data gathered
     * during step1. Can be run in parallel with step3.
     */
    void processBatch(const ExecutionState& state, batchCallback_t& batchCallback);

    void submit(vk::Fence &fence);
    void waitForCompletion(vk::Fence &fence);
};

}