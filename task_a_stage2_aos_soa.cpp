#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <vector>

struct Particle {
    float x, y, z;
    float vx, vy, vz;
    std::uint32_t color;
};

struct ParticlesSoA {
    std::vector<float> x, y, z;
    std::vector<float> vx, vy, vz;
    std::vector<std::uint32_t> color;

    explicit ParticlesSoA(std::size_t n)
        : x(n, 1.0f), y(n, 2.0f), z(n, 3.0f),
          vx(n, 0.1f), vy(n, 0.2f), vz(n, 0.3f),
          color(n, 0xFF00FF00u) {}
};

template <typename T>
void do_not_optimize(const T& val) {
    asm volatile("" : : "r,m"(val) : "memory");
}

double run_aos(std::vector<Particle>& particles, int steps) {
    const auto start = std::chrono::steady_clock::now();
    for (int s = 0; s < steps; ++s) {
        for (std::size_t i = 0; i < particles.size(); ++i) {
            particles[i].x += particles[i].vx;
            particles[i].y += particles[i].vy;
            particles[i].z += particles[i].vz;
        }
    }
    const auto end = std::chrono::steady_clock::now();
    do_not_optimize(particles[0].x);
    return std::chrono::duration<double, std::milli>(end - start).count();
}

double run_soa(ParticlesSoA& p, int steps) {
    const std::size_t n = p.x.size();
    float* __restrict x = p.x.data();
    float* __restrict y = p.y.data();
    float* __restrict z = p.z.data();
    const float* __restrict vx = p.vx.data();
    const float* __restrict vy = p.vy.data();
    const float* __restrict vz = p.vz.data();

    const auto start = std::chrono::steady_clock::now();
    for (int s = 0; s < steps; ++s) {
        for (std::size_t i = 0; i < n; ++i) {
            x[i] += vx[i];
            y[i] += vy[i];
            z[i] += vz[i];
        }
    }
    const auto end = std::chrono::steady_clock::now();
    do_not_optimize(x[0]);
    return std::chrono::duration<double, std::milli>(end - start).count();
}

double median(std::vector<double> v) {
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}

int main() {
    constexpr std::size_t N = 10'000'000;
    constexpr int STEPS = 10;
    constexpr int RUNS = 5;

    std::cout << "=== Этап 2: AoS vs SoA ===\n";
    std::cout << "Количество частиц: " << N << ", шагов в прогоне: " << STEPS
              << ", прогонов: " << RUNS << "\n";
    std::cout << "sizeof(Particle) = " << sizeof(Particle) << " байт\n\n";

    std::vector<Particle> aos(N, Particle{1.0f, 2.0f, 3.0f, 0.1f, 0.2f, 0.3f, 0xFF00FF00u});
    ParticlesSoA soa(N);

    run_aos(aos, 1);
    run_soa(soa, 1);

    std::vector<double> aos_times;
    std::vector<double> soa_times;
    aos_times.reserve(RUNS);
    soa_times.reserve(RUNS);

    for (int r = 0; r < RUNS; ++r) {
        double t_aos = run_aos(aos, STEPS);
        double t_soa = run_soa(soa, STEPS);
        aos_times.push_back(t_aos);
        soa_times.push_back(t_soa);
        std::cout << "Прогон " << (r + 1) << ": AoS = " << std::fixed << std::setprecision(2)
                  << t_aos << " мс | SoA = " << t_soa << " мс\n";
    }

    double med_aos = median(aos_times);
    double med_soa = median(soa_times);
    double min_aos = *std::min_element(aos_times.begin(), aos_times.end());
    double min_soa = *std::min_element(soa_times.begin(), soa_times.end());

    std::cout << "\nИтоги (" << STEPS << " шагов):\n";
    std::cout << "  AoS: медиана = " << med_aos << " мс, мин = " << min_aos << " мс\n";
    std::cout << "  SoA: медиана = " << med_soa << " мс, мин = " << min_soa << " мс\n";
    std::cout << "  Ускорение (AoS / SoA) по медиане: " << std::setprecision(2)
              << (med_aos / med_soa) << "x\n";

    return 0;
}