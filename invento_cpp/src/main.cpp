#include <iostream>
#include <string>
#include <exception>
#ifdef _WIN32
#include <windows.h>
#endif
#include "Inventory.h"
#include "SearchModule.h"
#include "AuditModule.h"
#include "FileModule.h"

void printDevices(const std::vector<Device>& list) {
    if (list.empty()) std::cout << "Список пуст.\n";
    for (const auto& d : list)
        std::cout << '[' << d.id << "] " << d.name << " | " << d.department
                  << " | лет: " << d.yearsInUse << " | исправен: "
                  << (d.isWorking ? "да" : "нет") << '\n';
}
int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    Inventory inv;
    inv.addDevice("Ноутбук", "Бухгалтерия", 4, true);
    inv.addDevice("Принтер", "Отдел кадров", 7, false);
    inv.addDevice("Монитор", "Бухгалтерия", 5, true);
    std::string choice;
    while (true) {
        std::cout << "\n=== InventoCPP ===\n1. Список | 2. Поиск | 3. Аудит | 4. Сохранить | 5. Загрузить | 0. Выход\nВыбор: ";
        if (!std::getline(std::cin, choice) || choice == "0") break;
        try {
            if (choice == "1") printDevices(inv.getAll());
            else if (choice == "2") {
                std::cout << "1. По отделу | 2. Неисправные: ";
                std::string mode;
                if (!std::getline(std::cin, mode)) break;
                if (mode == "1") {
                    std::cout << "Отдел: ";
                    std::string department;
                    if (!std::getline(std::cin, department)) break;
                    printDevices(SearchModule::findByDepartment(inv.getAll(), department));
                } else if (mode == "2") printDevices(SearchModule::getBrokenDevices(inv.getAll()));
                else std::cout << "Неизвестный вид поиска.\n";
            } else if (choice == "3") {
                std::cout << "К списанию: " << AuditModule::countForWriteOff(inv.getAll()) << '\n';
                for (const auto& d : inv.getAll())
                    if (AuditModule::needsReplacement(d)) printDevices({d});
            } else if (choice == "4" || choice == "5") {
                std::cout << (choice == "4" ? "Файл для записи (перезапись): " : "Файл для загрузки (замена реестра): ");
                std::string path;
                if (!std::getline(std::cin, path)) break;
                if (choice == "4")
                    std::cout << (FileModule::saveToFile(inv.getAll(), path) ? "Сохранено.\n" : "Ошибка сохранения.\n");
                else {
                    auto loaded = FileModule::loadFromFile(path);
                    inv.replaceAll(loaded);
                    std::cout << "Загружено записей: " << loaded.size() << '\n';
                }
            } else std::cout << "Неизвестный пункт меню.\n";
        } catch (const std::exception& error) {
            std::cout << "Ошибка: " << error.what() << '\n';
        }
    }
}
