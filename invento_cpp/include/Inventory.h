#pragma once
#include <vector>
#include "Device.h"
class Inventory {
    std::vector<Device> devices;
    int nextId = 1;
public:
    void addDevice(const std::string& name, const std::string& dept, int years, bool working);
    const std::vector<Device>& getAll() const;
    void replaceAll(const std::vector<Device>& loaded);
};
