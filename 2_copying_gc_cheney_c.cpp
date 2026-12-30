/**
 * Этап 2. Копирующий сборщик мусора (Copying GC) на основе алгоритма Cheney (C++17).
 * Компиляция: g++ -std=c++17 -Wall -Wextra copying_gc.cpp -o copying_gc
 */

#include <cassert>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

constexpr int NULL_ADDR = -1;

struct CopyObject {
    std::string name;
    std::vector<int> children;
    int forwarding_addr = NULL_ADDR;

    explicit CopyObject(std::string obj_name, std::vector<int> obj_children = {})
        : name(std::move(obj_name)), children(std::move(obj_children)) {}
};

class CopyingGC {
public:
    int capacity;
    std::vector<std::optional<CopyObject>> from_space;
    std::vector<std::optional<CopyObject>> to_space;
    int bump_ptr = 0;
    std::vector<int> roots;

    explicit CopyingGC(int cap)
        : capacity(cap), from_space(cap), to_space(cap) {
        if (cap <= 0) {
            throw std::invalid_argument("Вместимость пространства должна быть > 0");
        }
    }

    int allocate(const std::string& name, bool auto_collect = true) {
        if (bump_ptr >= capacity) {
            if (auto_collect) {
                collect();
            }
            if (bump_ptr >= capacity) {
                throw std::runtime_error("Ошибка выделения памяти: куча полностью заполнена.");
            }
        }

        int addr = bump_ptr++;
        from_space[addr].emplace(name);
        return addr;
    }

    CopyObject& get_object(int addr) {
        if (addr < 0 || addr >= capacity || !from_space[addr].has_value()) {
            throw std::out_of_range("Некорректный адрес объекта в from-space");
        }
        return *from_space[addr];
    }

    void add_child(int parent_addr, int child_addr) {
        get_object(parent_addr).children.push_back(child_addr);
    }

    size_t add_root(int addr) {
        roots.push_back(addr);
        return roots.size() - 1;
    }

    int copy(int addr) {
        if (addr == NULL_ADDR) {
            return NULL_ADDR;
        }

        if (addr < 0 || addr >= capacity || !from_space[addr].has_value()) {
            throw std::runtime_error("Попытка копирования по невалидному адресу");
        }

        CopyObject& old_obj = *from_space[addr];
        if (old_obj.forwarding_addr != NULL_ADDR) {
            return old_obj.forwarding_addr;
        }

        if (free_ptr_ >= capacity) {
            throw std::runtime_error(
                "Ошибка выделения памяти во время сборки: выжившие объекты не помещаются в to-space."
            );
        }

        int new_addr = free_ptr_++;
        to_space[new_addr].emplace(old_obj.name, old_obj.children);
        old_obj.forwarding_addr = new_addr;
        return new_addr;
    }

    int collect() {
        to_space.assign(capacity, std::nullopt);
        scan_ptr_ = 0;
        free_ptr_ = 0;

        for (int& root_addr : roots) {
            root_addr = copy(root_addr);
        }

        while (scan_ptr_ < free_ptr_) {
            CopyObject& obj = *to_space[scan_ptr_];
            for (int& child_addr : obj.children) {
                child_addr = copy(child_addr);
            }
            ++scan_ptr_;
        }

        std::swap(from_space, to_space);
        to_space.assign(capacity, std::nullopt);
        bump_ptr = free_ptr_;
        return bump_ptr;
    }

private:
    int scan_ptr_ = 0;
    int free_ptr_ = 0;
};

int main() {
    std::cout << "=== Тестирование Этапа 2: Copying GC / Cheney (C++) ===\n";
    CopyingGC gc(6);

    int addr_a = gc.allocate("A");
    int addr_x = gc.allocate("X_garbage");
    int addr_b = gc.allocate("B");
    int addr_y = gc.allocate("Y_garbage");
    int addr_c = gc.allocate("C");
    int addr_d = gc.allocate("D_shared");

    gc.add_child(addr_a, addr_b);
    gc.add_child(addr_a, addr_c);
    gc.add_child(addr_a, NULL_ADDR);
    gc.add_child(addr_b, addr_d);
    gc.add_child(addr_c, addr_d);
    gc.add_child(addr_d, addr_a);
    gc.add_child(addr_x, addr_y);

    size_t root_idx = gc.add_root(addr_a);

    std::cout << "Занято в from-space до сборки: " << gc.bump_ptr << "/" << gc.capacity << "\n";
    int survived = gc.collect();
    std::cout << "Выжило после сборки: " << survived << "/" << gc.capacity << "\n";

    assert(survived == 4);
    std::unordered_set<std::string> names;
    for (int i = 0; i < gc.bump_ptr; ++i) {
        names.insert(gc.from_space[i]->name);
    }
    assert((names == std::unordered_set<std::string>{"A", "B", "C", "D_shared"}));

    int new_a = gc.roots[root_idx];
    const CopyObject& obj_a = gc.get_object(new_a);
    assert(obj_a.name == "A");
    assert(obj_a.children[2] == NULL_ADDR);

    const CopyObject& obj_b = gc.get_object(obj_a.children[0]);
    const CopyObject& obj_c = gc.get_object(obj_a.children[1]);
    assert(obj_b.children[0] == obj_c.children[0]);

    const CopyObject& obj_d = gc.get_object(obj_b.children[0]);
    assert(obj_d.name == "D_shared");
    assert(obj_d.children[0] == new_a);

    CopyingGC small_gc(2);
    int r1 = small_gc.allocate("Live1");
    int r2 = small_gc.allocate("Live2");
    small_gc.add_root(r1);
    small_gc.add_root(r2);

    bool caught_oom = false;
    try {
        small_gc.allocate("Overflow");
    } catch (const std::runtime_error& e) {
        caught_oom = true;
        std::cout << "Успешно поймана ожидаемая ошибка переполнения: " << e.what() << "\n";
    }
    assert(caught_oom);

    std::cout << "Все тесты Этапа 2 успешно пройдены!\n";
    return 0;
}