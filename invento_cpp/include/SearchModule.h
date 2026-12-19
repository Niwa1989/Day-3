#pragma once
#include "Device.h"
#include <vector>
namespace SearchModule {
    std::vector<Device> findByDepartment(const std::vector<Device>& list, const std::string& dept);
    std::vector<Device> getBrokenDevices(const std::vector<Device>& list);
}
