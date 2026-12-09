#include "device.h"

#include <set>



using namespace Compute;

Device::Device(const vk::PhysicalDevice &pd) :
    queueDistribution(initQueuesDistribution(pd)),
    device(initLogicalDevice(pd)),
    compute(initComputeQueue()),
    limits(initLimits(pd)),
    subgroupProps(initSubgroupProps(pd))
{ }

void Device::destroy() {
    device.freeCommandBuffers(compute.commandPool, compute.buffer);

    device.destroyCommandPool(compute.commandPool);

    device.destroy();
}

bool Device::isDeviceSuitable(const vk::PhysicalDevice &pd) {
    vk::PhysicalDeviceFeatures features{};
    pd.getFeatures(&features);

    if (!features.shaderInt64) return false;

    return getQueueDistribution(pd).has_value();
}

Device::QueueDistribution Device::initQueuesDistribution(const vk::PhysicalDevice &pd) const {
    const auto output = getQueueDistribution(pd);

    return output.value();
}

vk::Device Device::initLogicalDevice(const vk::PhysicalDevice &pd) {
    constexpr std::array<float, 1> priorities = { 1.0f };

    std::set<std::uint32_t> uniqueQueues;
    uniqueQueues.insert(queueDistribution.data.begin(), queueDistribution.data.end());

    std::vector<vk::DeviceQueueCreateInfo> queueCreateInfos;
    for (const auto queueIndex : uniqueQueues) {
        queueCreateInfos.push_back(vk::DeviceQueueCreateInfo{
            .queueFamilyIndex = queueIndex,
            .queueCount = priorities.size(),
            .pQueuePriorities = priorities.data()
        });
    }

    vk::DeviceCreateInfo deviceCreateInfo{
        .queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size()),
        .pQueueCreateInfos = queueCreateInfos.data()
    };

    return pd.createDevice(deviceCreateInfo);
}

vk::PhysicalDeviceLimits Device::initLimits(const vk::PhysicalDevice &pd) {
    vk::PhysicalDeviceProperties props{};
    pd.getProperties(&props);
    return props.limits;
}

vk::PhysicalDeviceSubgroupProperties Device::initSubgroupProps(const vk::PhysicalDevice &pd) {
    vk::PhysicalDeviceSubgroupProperties subgroupProps{};
    vk::PhysicalDeviceProperties2 props2 = {
        .pNext = &subgroupProps
    };

    pd.getProperties2(&props2);

    return subgroupProps;
}

Device::Queue Device::initComputeQueue() {
    return getQueue(queueDistribution.compute());
}

std::optional<Device::QueueDistribution> Device::getQueueDistribution(const vk::PhysicalDevice &pd) {
    const auto queueFamilies = pd.getQueueFamilyProperties();

    Device::QueueDistribution output;

    struct Entry{
        bool found = false;
        const vk::QueueFlagBits flags;
        std::uint32_t& store;
    };
    std::array<Entry, 1> queuesToFind{
        Entry{.flags = vk::QueueFlagBits::eCompute, .store = output.compute()}
    };

    for (std::uint32_t i = 0; i < queueFamilies.size(); i++) {
        for (auto& entry : queuesToFind) {
            if (!entry.found && queueFamilies[i].queueFlags & entry.flags) {
                entry.found = true;
                entry.store = i;
            }
        }
    }

    for (const auto& entry : queuesToFind) {
        if (!entry.found) return {};
    }

    return output;
}

Device::Queue Device::getQueue(uint32_t familyIndex) {
    Queue output;

    output.queue = device.getQueue(familyIndex, 0);

    vk::CommandPoolCreateInfo cmdPoolCreateInfo{
        .flags = vk::CommandPoolCreateFlagBits::eTransient | vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
        .queueFamilyIndex = familyIndex
    };

    output.commandPool = device.createCommandPool(cmdPoolCreateInfo);

    vk::CommandBufferAllocateInfo allocateBufferInfo{
        .commandPool = output.commandPool,
        .level = vk::CommandBufferLevel::ePrimary,
        .commandBufferCount = 1
    };

    output.buffer = device.allocateCommandBuffers(allocateBufferInfo)[0];

    return output;
}