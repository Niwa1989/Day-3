#include "FileModule.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <set>
#include <climits>
namespace {
int parseInt(const std::string& text) {
    std::size_t used = 0;
    int value = std::stoi(text, &used);
    if (used != text.size()) throw std::runtime_error("Invalid integer");
    return value;
}
bool validText(const std::string& text) {
    return !text.empty() && text.find_first_of(";\r\n") == std::string::npos;
}
}
namespace FileModule {
bool saveToFile(const std::vector<Device>& list, const std::string& filename) {
    for (const auto& d : list)
        if (!validText(d.name) || !validText(d.department)) return false;
    std::ofstream out(filename);
    if (!out) return false;
    for (const auto& d : list)
        out << d.id << ';' << d.name << ';' << d.department << ';'
            << d.yearsInUse << ';' << (d.isWorking ? 1 : 0) << '\n';
    out.close();
    return !out.fail();
}
std::vector<Device> loadFromFile(const std::string& filename) {
    std::ifstream in(filename);
    if (!in) throw std::runtime_error("Cannot open input file");
    std::vector<Device> result;
    std::set<int> ids;
    std::string line;
    int lineNumber = 0;
    while (std::getline(in, line)) {
        ++lineNumber;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        try {
            std::istringstream row(line);
            std::string fields[5];
            for (int i = 0; i < 5; ++i)
                if (!std::getline(row, fields[i], ';')) throw std::runtime_error("Missing field");
            if (row.rdbuf()->in_avail() != 0 || line.back() == ';')
                throw std::runtime_error("Extra field");
            Device d{parseInt(fields[0]), fields[1], fields[2], parseInt(fields[3]), false};
            int working = parseInt(fields[4]);
            if (d.id <= 0 || d.id == INT_MAX || d.yearsInUse < 0 ||
                !validText(d.name) || !validText(d.department) ||
                (working != 0 && working != 1) || !ids.insert(d.id).second)
                throw std::runtime_error("Invalid record");
            d.isWorking = working == 1;
            result.push_back(d);
        } catch (const std::exception&) {
            throw std::runtime_error("Invalid record at line " + std::to_string(lineNumber));
        }
    }
    if (in.bad()) throw std::runtime_error("File read failed");
    return result;
}
}
