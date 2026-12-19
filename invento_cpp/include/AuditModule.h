#pragma once
#include "Device.h"
#include <vector>
namespace AuditModule {
    const int MAX_SERVICE_YEARS = 5;
    bool needsReplacement(const Device& d);
    int countForWriteOff(const std::vector<Device>& list);
}
