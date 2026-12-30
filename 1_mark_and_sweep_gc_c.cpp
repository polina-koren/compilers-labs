/**
 * Этап 1. Базовый сборщик мусора Mark-and-Sweep на C++17.
 * Компиляция: g++ -std=c++17 -Wall -Wextra mark_and_sweep.cpp -o mark_and_sweep
 */

#include <algorithm>
#include <cassert>
#include <iostream>
#include <string>
#include <unordered_set>
#include <vector>

struct GCObject {
    int id;
    std::string name;
    bool marked = false;
    std::vector<GCObject*> children;

    GCObject(int obj_id, std::string obj_name)
        : id(obj_id), name(std::move(obj_name)) {}

    void add_child(GCObject* child) {
        children.push_back(child);
    }
};

class MarkSweepGC {
public:
    std::vector<GCObject*> roots;
    std::vector<GCObject*> heap;

    ~MarkSweepGC() {
        for (GCObject* obj : heap) {
            delete obj;
        }
        heap.clear();
        roots.clear();
    }

    GCObject* allocate(const std::string& name = "") {
        std::string obj_name = name.empty() ? ("Obj_" + std::to_string(next_id_)) : name;
        auto* obj = new GCObject(next_id_++, obj_name);
        heap.push_back(obj);
        return obj;
    }

    void add_root(GCObject* obj) {
        roots.push_back(obj);
    }

    void remove_root(GCObject* obj) {
        roots.erase(std::remove(roots.begin(), roots.end(), obj), roots.end());
    }

    void mark() {
        std::vector<GCObject*> worklist;

        for (GCObject* root : roots) {
            if (root != nullptr && !root->marked) {
                root->marked = true;
                worklist.push_back(root);
            }
        }

        while (!worklist.empty()) {
            GCObject* current = worklist.back();
            worklist.pop_back();

            for (GCObject* child : current->children) {
                if (child != nullptr && !child->marked) {
                    child->marked = true;
                    worklist.push_back(child);
                }
            }
        }
    }

    int sweep() {
        std::vector<GCObject*> new_heap;
        new_heap.reserve(heap.size());
        int freed_count = 0;

        for (GCObject* obj : heap) {
            if (obj->marked) {
                obj->marked = false;
                new_heap.push_back(obj);
            } else {
                delete obj;
                ++freed_count;
            }
        }

        heap = std::move(new_heap);
        return freed_count;
    }

    int collect() {
        mark();
        return sweep();
    }

private:
    int next_id_ = 1;
};

int main() {
    std::cout << "=== Тестирование Этапа 1: Mark-and-Sweep (C++) ===\n";
    MarkSweepGC gc;

    GCObject* obj_a = gc.allocate("A_root");
    GCObject* obj_b = gc.allocate("B_reachable");
    GCObject* obj_c = gc.allocate("C_reachable");

    obj_a->add_child(obj_b);
    obj_a->add_child(nullptr);
    obj_b->add_child(obj_a);
    obj_b->add_child(obj_c);

    GCObject* obj_d = gc.allocate("D_unreachable_cycle");
    GCObject* obj_e = gc.allocate("E_unreachable_cycle");
    GCObject* obj_f = gc.allocate("F_unreachable");
    (void)obj_f;

    obj_d->add_child(obj_e);
    obj_e->add_child(obj_d);
    obj_e->add_child(nullptr);

    gc.add_root(obj_a);
    gc.add_root(nullptr);

    std::cout << "Объектов в куче до сборки: " << gc.heap.size() << "\n";

    int freed = gc.collect();
    std::cout << "Освобождено объектов: " << freed << "\n";
    std::cout << "Объектов в куче после сборки: " << gc.heap.size() << "\n";

    assert(freed == 3);

    std::unordered_set<GCObject*> expected_alive = {obj_a, obj_b, obj_c};
    std::unordered_set<GCObject*> actual_alive(gc.heap.begin(), gc.heap.end());
    assert(actual_alive == expected_alive);

    for (GCObject* obj : gc.heap) {
        assert(!obj->marked);
        for (GCObject* child : obj->children) {
            if (child != nullptr) {
                assert(actual_alive.count(child) == 1);
            }
        }
    }

    gc.remove_root(obj_a);
    int freed_all = gc.collect();
    assert(freed_all == 3);
    assert(gc.heap.empty());

    std::cout << "Все тесты Этапа 1 успешно пройдены!\n";
    return 0;
}