#include <iostream>
#include "simulation_core.h"

int main() {
    asn::SimulationEngine sim(42);
    for (int i = 0; i < 40; ++i) {
        sim.step(1.0);
    }
    auto s = sim.snapshot();
    std::cout << "Time: " << s.timeSec << "\n";
    std::cout << "Spawned: " << s.totalSpawned << " Active: " << s.activeTracks
              << " Destroyed: " << s.destroyed << " Escaped: " << s.escaped << "\n\n";
    std::cout << "Recent logs:\n";
    int shown = 0;
    for (const auto& line : s.logs) {
        std::cout << line << "\n";
        if (++shown == 8) break;
    }
    std::cout << "\nRows:\n";
    for (const auto& row : s.rows) {
        std::cout << row.id << " | " << row.predictedType << " | " << row.distance << " | " << row.status << " | " << row.route << "\n";
    }
    return 0;
}
