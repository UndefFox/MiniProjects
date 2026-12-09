#pragma once

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan.hpp>

#include "device.h"
#include "computepass.h"
#include "params.h"
#include "storage.h"
#include "types.h"



namespace Compute {

class Instance {
public:
    Params params;
    vk::Instance instance;
    vk::PhysicalDevice physicalDevice;
    Device device;
    Storage storage;
    ComputePass computePass;


public:
    Instance(Params params);
    ~Instance();

    void execute(batchCallback_t batchCallback);

private:
    vk::Instance initInstance();
    vk::PhysicalDevice choosePhysicalDevice();
};

}