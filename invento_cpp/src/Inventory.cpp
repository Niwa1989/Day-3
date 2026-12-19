#include "Inventory.h"
#include <algorithm>
#include <climits>
#include <stdexcept>
void Inventory::addDevice(const std::string& name, const std::string& dept, int years, bool working) {
    if (nextId == INT_MAX) throw std::overflow_error("ID limit reached");
    devices.push_back({nextId++, name, dept, years, working});
}
const std::vector<Device>& Inventory::getAll() const { return devices; }
void Inventory::replaceAll(const std::vector<Device>& loaded) {
    devices = loaded;
    nextId = 1;
    for (const auto& d : devices) nextId = std::max(nextId, d.id + 1);
}
