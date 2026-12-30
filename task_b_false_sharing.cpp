#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#ifdef __linux__
#include <pthread.h>
#include <sched.h>
#endif

constexpr std::size_t CACHE_LINE_SIZE = 64;

// Вариант A: оба счётчика в одной кэш-линии (смещения 0x0 и 0x8)
struct alignas(CACHE_LINE_SIZE) AdjacentCounters {
    std::atomic<std::uint64_t> counters[2]{};
};

// Вариант B: каждый счётчик в собственной 64-байтовой кэш-линии
struct alignas(CACHE_LINE_SIZE) PaddedCounter {
    std::atomic<std::uint64_t> value{0};
};

void pin_thread_to_core(int core_id) {
#ifdef __linux__
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(core_id, &cpuset);
    pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset);
#else
    (void)core_id;
#endif
}

int get_current_core() {
#ifdef __linux__
    return sched_getcpu();
#else
    return -1;
#endif
}

double run_adjacent(std::uint64_t iterations, int& cpu0, int& cpu1) {
    static AdjacentCounters shared_counters;
    shared_counters.counters[0].store(0, std::memory_order_relaxed);
    shared_counters.counters[1].store(0, std::memory_order_relaxed);

    const auto start = std::chrono::steady_clock::now();

    std::thread t0([&]() {
        pin_thread_to_core(0);
        cpu0 = get_current_core();
        for (std::uint64_t i = 0; i < iterations; ++i) {
            shared_counters.counters[0].fetch_add(1, std::memory_order_relaxed);
        }
    });

    std::thread t1([&]() {
        pin_thread_to_core(1);
        cpu1 = get_current_core();
        for (std::uint64_t i = 0; i < iterations; ++i) {
            shared_counters.counters[1].fetch_add(1, std::memory_order_relaxed);
        }
    });

    t0.join();
    t1.join();

    const auto end = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(end - start).count();
}

double run_padded(std::uint64_t iterations, int& cpu0, int& cpu1) {
    static PaddedCounter padded_counters[2];
    padded_counters[0].value.store(0, std::memory_order_relaxed);
    padded_counters[1].value.store(0, std::memory_order_relaxed);

    const auto start = std::chrono::steady_clock::now();

    std::thread t0([&]() {
        pin_thread_to_core(0);
        cpu0 = get_current_core();
        for (std::uint64_t i = 0; i < iterations; ++i) {
            padded_counters[0].value.fetch_add(1, std::memory_order_relaxed);
        }
    });

    std::thread t1([&]() {
        pin_thread_to_core(1);
        cpu1 = get_current_core();
        for (std::uint64_t i = 0; i < iterations; ++i) {
            padded_counters[1].value.fetch_add(1, std::memory_order_relaxed);
        }
    });

    t0.join();
    t1.join();

    const auto end = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(end - start).count();
}

double median(std::vector<double> v) {
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}

int main(int argc, char* argv[]) {
    constexpr std::uint64_t ITERATIONS = 100'000'000;
    constexpr int RUNS = 5;

    // Режим для чистого профилирования perf c2c (только медленный вариант A)
    if (argc > 1 && std::string(argv[1]) == "--adjacent-only") {
        int c0 = -1, c1 = -1;
        double t = run_adjacent(ITERATIONS * 2, c0, c1);
        std::cout << "Adjacent only (perf c2c mode): " << t << " мс (CPU " << c0 << ", CPU " << c1 << ")\n";
        return 0;
    }

    std::cout << "=== Задача B: False Sharing ===\n";
    std::cout << "Итераций на поток: " << ITERATIONS << ", прогонов: " << RUNS << "\n";
    std::cout << "sizeof(AdjacentCounters) = " << sizeof(AdjacentCounters)
              << " байт, sizeof(PaddedCounter) = " << sizeof(PaddedCounter) << " байт\n\n";

    std::vector<double> adj_times, pad_times;
    int cpu0 = -1, cpu1 = -1;

    for (int r = 0; r < RUNS; ++r) {
        double t_adj = run_adjacent(ITERATIONS, cpu0, cpu1);
        double t_pad = run_padded(ITERATIONS, cpu0, cpu1);
        adj_times.push_back(t_adj);
        pad_times.push_back(t_pad);
        std::cout << "Прогон " << (r + 1) << " (CPU " << cpu0 << " & CPU " << cpu1 << "): "
                  << std::fixed << std::setprecision(2)
                  << "Вариант A (Adjacent) = " << t_adj << " мс | "
                  << "Вариант B (Padded) = " << t_pad << " мс\n";
    }

    double med_adj = median(adj_times);
    double med_pad = median(pad_times);
    double min_adj = *std::min_element(adj_times.begin(), adj_times.end());
    double min_pad = *std::min_element(pad_times.begin(), pad_times.end());

    std::cout << "\nИтоги:\n";
    std::cout << "  Вариант A (Adjacent): медиана = " << med_adj << " мс, мин = " << min_adj << " мс\n";
    std::cout << "  Вариант B (Padded)  : медиана = " << med_pad << " мс, мин = " << min_pad << " мс\n";
    std::cout << "  Ускорение варианта B относительно A: " << std::setprecision(2)
              << (med_adj / med_pad) << "x\n";

    return 0;
}