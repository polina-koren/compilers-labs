/**
 * Этап 3. Поколенческий сборщик мусора (Generational GC) на C++17:
 * - Nursery (младшее поколение): копирующий сборщик (Cheney).
 * - Old Generation (старшее поколение): Mark-and-Sweep.
 * - Promotion, Remembered Set, Write Barrier, Minor GC и Major GC.
 *
 * Компиляция: g++ -std=c++17 -Wall -Wextra generational_gc.cpp -o generational_gc
 */

#include <algorithm>
#include <cassert>
#include <iostream>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

enum class Gen { None, Young, Old };

struct Ref {
    Gen gen = Gen::None;
    int addr = -1;

    static Ref null() { return {Gen::None, -1}; }
    static Ref young(int a) { return {Gen::Young, a}; }
    static Ref old(int id) { return {Gen::Old, id}; }

    bool is_null() const { return gen == Gen::None; }
    bool is_young() const { return gen == Gen::Young; }
    bool is_old() const { return gen == Gen::Old; }

    bool operator==(const Ref& other) const {
        return gen == other.gen && addr == other.addr;
    }
    bool operator!=(const Ref& other) const { return !(*this == other); }
};

struct GenObject {
    int id;
    std::string name;
    int age = 0;
    std::vector<Ref> children;

    Ref forwarding = Ref::null();
    bool marked = false;

    GenObject(int obj_id, std::string obj_name, int obj_age = 0, std::vector<Ref> obj_children = {})
        : id(obj_id), name(std::move(obj_name)), age(obj_age), children(std::move(obj_children)) {}
};

class GenerationalGC {
public:
    int nursery_capacity;
    size_t old_capacity;
    int promotion_threshold;

    std::vector<std::optional<GenObject>> from_space;
    std::vector<std::optional<GenObject>> to_space;
    int bump_ptr = 0;

    std::unordered_map<int, GenObject> old_gen;

    std::vector<Ref> roots;
    std::set<int> remembered_set;

    int minor_gc_count = 0;
    int major_gc_count = 0;
    int promoted_count = 0;

    GenerationalGC(int nursery_cap = 8, size_t old_cap = 16, int promo_threshold = 2)
        : nursery_capacity(nursery_cap),
          old_capacity(old_cap),
          promotion_threshold(promo_threshold),
          from_space(nursery_cap),
          to_space(nursery_cap) {}

    Ref allocate(const std::string& name = "") {
        if (bump_ptr >= nursery_capacity) {
            minor_gc();
            if (bump_ptr >= nursery_capacity) {
                throw std::runtime_error("Переполнение nursery после Minor GC.");
            }
        }

        int obj_id = next_id_++;
        std::string obj_name = name.empty() ? ("Obj_" + std::to_string(obj_id)) : name;
        int addr = bump_ptr++;
        from_space[addr].emplace(obj_id, obj_name, 0);
        return Ref::young(addr);
    }

    GenObject& deref(Ref ref) {
        if (ref.is_young()) {
            if (ref.addr < 0 || ref.addr >= bump_ptr || !from_space[ref.addr].has_value()) {
                throw std::out_of_range("Невалидная ссылка на молодой объект");
            }
            return *from_space[ref.addr];
        }
        if (ref.is_old()) {
            auto it = old_gen.find(ref.addr);
            if (it == old_gen.end()) {
                throw std::out_of_range("Висячая ссылка на старый объект");
            }
            return it->second;
        }
        throw std::invalid_argument("Попытка разыменования null-ссылки");
    }

    size_t add_root(Ref ref) {
        roots.push_back(ref);
        return roots.size() - 1;
    }

    void remove_root(Ref ref) {
        roots.erase(std::remove(roots.begin(), roots.end(), ref), roots.end());
    }

    void write_barrier(Ref parent, Ref child) {
        if (parent.is_old() && child.is_young()) {
            remembered_set.insert(parent.addr);
        }
    }

    void add_child(Ref parent, Ref child) {
        deref(parent).children.push_back(child);
        write_barrier(parent, child);
    }

    void set_child(Ref parent, size_t index, Ref child) {
        deref(parent).children.at(index) = child;
        write_barrier(parent, child);
    }

    bool has_young_child(const GenObject& obj) const {
        return std::any_of(obj.children.begin(), obj.children.end(),
                           [](const Ref& c) { return c.is_young(); });
    }

    void minor_gc() {
        ++minor_gc_count;
        to_space.assign(nursery_capacity, std::nullopt);
        int scan_ptr = 0;
        int free_ptr = 0;
        std::vector<int> promoted_to_scan;
        std::set<int> new_remembered_set;

        auto evacuate = [&](Ref ref) -> Ref {
            if (ref.is_null() || ref.is_old()) {
                return ref;
            }

            GenObject& old_obj = *from_space[ref.addr];
            if (!old_obj.forwarding.is_null()) {
                return old_obj.forwarding;
            }

            int next_age = old_obj.age + 1;

            if (next_age >= promotion_threshold) {
                int old_id = next_old_id_++;
                old_gen.emplace(old_id, GenObject(old_obj.id, old_obj.name, next_age, old_obj.children));
                Ref new_ref = Ref::old(old_id);
                old_obj.forwarding = new_ref;
                promoted_to_scan.push_back(old_id);
                ++promoted_count;
                return new_ref;
            }

            if (free_ptr >= nursery_capacity) {
                throw std::runtime_error("Переполнение to-space во время Minor GC.");
            }

            int new_addr = free_ptr++;
            to_space[new_addr].emplace(old_obj.id, old_obj.name, next_age, old_obj.children);
            Ref new_ref = Ref::young(new_addr);
            old_obj.forwarding = new_ref;
            return new_ref;
        };

        for (Ref& root : roots) {
            root = evacuate(root);
        }

        for (int old_id : remembered_set) {
            auto it = old_gen.find(old_id);
            if (it == old_gen.end()) continue;
            GenObject& old_obj = it->second;
            for (Ref& child : old_obj.children) {
                child = evacuate(child);
            }
            if (has_young_child(old_obj)) {
                new_remembered_set.insert(old_id);
            }
        }

        while (scan_ptr < free_ptr || !promoted_to_scan.empty()) {
            while (scan_ptr < free_ptr) {
                GenObject& young_obj = *to_space[scan_ptr];
                for (Ref& child : young_obj.children) {
                    child = evacuate(child);
                }
                ++scan_ptr;
            }

            while (!promoted_to_scan.empty()) {
                int p_id = promoted_to_scan.back();
                promoted_to_scan.pop_back();
                GenObject& p_obj = old_gen.at(p_id);
                for (Ref& child : p_obj.children) {
                    child = evacuate(child);
                }

                if (has_young_child(p_obj)) {
                    new_remembered_set.insert(p_id);
                }
            }
        }

        std::swap(from_space, to_space);
        to_space.assign(nursery_capacity, std::nullopt);
        bump_ptr = free_ptr;
        remembered_set = std::move(new_remembered_set);

        if (old_gen.size() > old_capacity) {
            major_gc();
            if (old_gen.size() > old_capacity) {
                throw std::runtime_error("Переполнение старшего поколения после Major GC.");
            }
        }
    }

    int major_gc() {
        ++major_gc_count;
        std::vector<int> worklist;

        auto mark_old = [&](Ref ref) {
            if (!ref.is_old()) return;
            auto it = old_gen.find(ref.addr);
            if (it != old_gen.end() && !it->second.marked) {
                it->second.marked = true;
                worklist.push_back(ref.addr);
            }
        };

        for (const Ref& root : roots) {
            mark_old(root);
        }

        for (int i = 0; i < bump_ptr; ++i) {
            if (!from_space[i].has_value()) continue;
            for (const Ref& child : from_space[i]->children) {
                mark_old(child);
            }
        }

        while (!worklist.empty()) {
            int curr_id = worklist.back();
            worklist.pop_back();
            for (const Ref& child : old_gen.at(curr_id).children) {
                mark_old(child);
            }
        }

        int freed_count = 0;
        for (auto it = old_gen.begin(); it != old_gen.end(); ) {
            if (it->second.marked) {
                it->second.marked = false;
                ++it;
            } else {
                it = old_gen.erase(it);
                ++freed_count;
            }
        }

        std::set<int> updated_remset;
        for (int old_id : remembered_set) {
            auto it = old_gen.find(old_id);
            if (it != old_gen.end() && has_young_child(it->second)) {
                updated_remset.insert(old_id);
            }
        }
        remembered_set = std::move(updated_remset);

        return freed_count;
    }

private:
    int next_id_ = 1;
    int next_old_id_ = 1;
};

int main() {
    std::cout << "=== Тестирование Этапа 3: Generational GC (C++) ===\n";
    GenerationalGC gc(4, 5, 2);

    size_t long_lived_idx = gc.add_root(gc.allocate("LongLived"));

    for (int i = 0; i < 10; ++i) {
        gc.allocate("Temp_" + std::to_string(i));
    }

    Ref long_lived = gc.roots[long_lived_idx];
    std::cout << "Minor GC: " << gc.minor_gc_count
              << ", Продвинуто в old: " << gc.promoted_count
              << ", В old_gen: " << gc.old_gen.size() << "\n";
    assert(long_lived.is_old());

    Ref young_child = gc.allocate("YoungChild_of_Old");
    gc.add_child(long_lived, young_child);
    assert(gc.remembered_set.count(long_lived.addr) == 1);

    gc.minor_gc();
    Ref updated_young = gc.deref(long_lived).children[0];
    assert(updated_young.is_young());
    assert(gc.deref(updated_young).name == "YoungChild_of_Old");
    assert(gc.deref(updated_young).age == 1);
    assert(gc.remembered_set.count(long_lived.addr) == 1);

    gc.minor_gc();
    Ref promoted_child = gc.deref(long_lived).children[0];
    assert(promoted_child.is_old());
    assert(gc.remembered_set.count(long_lived.addr) == 0);

    size_t p_root_idx = gc.add_root(gc.allocate("ParentYoung"));
    gc.minor_gc();

    Ref parent_young = gc.roots[p_root_idx];
    Ref fresh_young = gc.allocate("FreshYoung");
    gc.add_child(parent_young, fresh_young);

    gc.minor_gc();
    Ref promoted_parent = gc.roots[p_root_idx];
    assert(promoted_parent.is_old());
    assert(gc.remembered_set.count(promoted_parent.addr) == 1);

    Ref nursery_holder = gc.allocate("NurseryHolder");
    gc.add_root(nursery_holder);
    gc.add_child(nursery_holder, promoted_parent);

    gc.remove_root(long_lived);
    gc.remove_root(promoted_parent);

    int freed_old = gc.major_gc();
    std::cout << "Major GC освободил старых объектов: " << freed_old << "\n";
    std::cout << "Осталось в old_gen: " << gc.old_gen.size() << "\n";

    assert(freed_old == 2);
    assert(gc.old_gen.count(promoted_parent.addr) == 1);
    assert(gc.old_gen.count(long_lived.addr) == 0);

    std::cout << "Все тесты Этапа 3 успешно пройдены!\n";
    return 0;
}