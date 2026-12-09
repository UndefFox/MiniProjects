#include "instance.h"



using namespace Compute;

Instance::Instance(Params _params) :
    params(_params),
    instance(initInstance()),
    physicalDevice(choosePhysicalDevice()),
    device(physicalDevice),
    storage(params, physicalDevice, device),
    computePass(params, device, storage)
{ }

Instance::~Instance() {
    computePass.destroy();
    storage.destroy();
    device.destroy();
    instance.destroy();
}

vk::Instance Instance::initInstance() {
    vk::ApplicationInfo applicationInfo{
        .pApplicationName   = "Model compute",
        .applicationVersion = vk::makeVersion(0, 0, 1),
        .pEngineName        = "Fox engine",
        .engineVersion      = vk::makeVersion(0, 0, 1),
        .apiVersion         = vk::ApiVersion13
    };

    vk::InstanceCreateInfo instanceCreateInfo{
        .pApplicationInfo = &applicationInfo
    };

    return vk::createInstance(instanceCreateInfo);
}

vk::PhysicalDevice Instance::choosePhysicalDevice() {
    auto allDevices = instance.enumeratePhysicalDevices();

    for (vk::PhysicalDevice& device : allDevices) {
        if (!Device::isDeviceSuitable(device)) continue;

        return device;
    }

    throw std::runtime_error("Couldn't find sutable device to render!");
}

void Instance::execute(batchCallback_t batchCallback) {
    computePass.execute(batchCallback);
}
