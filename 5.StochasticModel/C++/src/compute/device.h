#pragma once

#include <cstdint>
#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan.hpp>



namespace Compute {

class Device {
private:
    struct QueueDistribution {
        std::array<std::uint32_t, 1> data;

        std::uint32_t& compute() { return data[0]; };
    };

    struct Queue {
        vk::Queue queue;
        vk::CommandPool commandPool;
        vk::CommandBuffer buffer;
    };


public:
    QueueDistribution queueDistribution;
    vk::Device device;
    vk::PhysicalDeviceLimits limits;
    vk::PhysicalDeviceSubgroupProperties subgroupProps;

    Queue compute;


public:
    Device(const vk::PhysicalDevice& pd);


    void destroy();

    static bool isDeviceSuitable(const vk::PhysicalDevice &pd);

private:
    QueueDistribution initQueuesDistribution(const vk::PhysicalDevice &pd) const;
    vk::Device initLogicalDevice(const vk::PhysicalDevice &pd);
    Queue initComputeQueue();
    vk::PhysicalDeviceLimits initLimits(const vk::PhysicalDevice &pd);
    vk::PhysicalDeviceSubgroupProperties initSubgroupProps(const vk::PhysicalDevice &pd);

    static std::optional<QueueDistribution> getQueueDistribution(const vk::PhysicalDevice &pd);
    Queue getQueue(std::uint32_t familyIndex);
};

}