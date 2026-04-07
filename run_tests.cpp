#include "instance.hpp"
#include "heuristics.hpp"
#include "solution.hpp"
#include <iostream>
#include <fstream>
#include <limits>
#include <vector>
#include <string>
#include <sstream>
#include <filesystem>

struct Stats {
    int min_val = std::numeric_limits<int>::max();
    int max_val = std::numeric_limits<int>::min();
    long long sum = 0;
    int count = 0;
    std::vector<int> best_cycle;

    void add(int val, const std::vector<int>& cycle) {
        if (val > max_val) {
            max_val = val;
            best_cycle = cycle;
        }
        if (val < min_val) min_val = val;
        sum += val;
        count++;
    }

    std::string toString() const {
        if (count == 0) return "N/A";
        double avg = static_cast<double>(sum) / count;
        char buffer[100];
        snprintf(buffer, sizeof(buffer), "%.2f (%d-%d)", avg, min_val, max_val);
        return std::string(buffer);
    }
};

int getPathLength(const Instance& inst, const std::vector<int>& cycle) {
    if (cycle.empty()) return 0;
    int dist = 0;
    for (size_t i = 0; i < cycle.size(); ++i) {
        dist += inst.distance_matrix[cycle[i]][cycle[(i + 1) % cycle.size()]];
    }
    return dist;
}

struct InstanceResults {
    Stats phase1_NNa, phase1_NN, phase1_GCa, phase1_GC, phase1_Reg2, phase1_WReg2;
    Stats phase2_Rand, phase2_NNa, phase2_NN, phase2_GCa, phase2_GC, phase2_Reg2, phase2_WReg2;
};

InstanceResults runAllExperiments(const Instance& inst) {
    InstanceResults res;
    Heuristics solver;
    const int NUM_RUNS = 200;

    for (int i = 0; i < NUM_RUNS; ++i) {
        int start_node = i % inst.size;

        // Losowe rozwiązanie
        std::vector<int> c_Rand = solver.randomSolution(inst);
        Solution s_Rand(c_Rand, inst, true);
        res.phase2_Rand.add(s_Rand.objective_value, s_Rand.path);

        // NNa
        std::vector<int> c_NNa = solver.nearestNeighborPhaseOne(inst, start_node, false);
        res.phase1_NNa.add(getPathLength(inst, c_NNa), c_NNa);
        solver.phaseTwo(inst, c_NNa);
        Solution s_NNa(c_NNa, inst, true);
        res.phase2_NNa.add(s_NNa.objective_value, s_NNa.path);

        // NN
        std::vector<int> c_NN = solver.nearestNeighborPhaseOne(inst, start_node, true);
        res.phase1_NN.add(getPathLength(inst, c_NN), c_NN);
        solver.phaseTwo(inst, c_NN);
        Solution s_NN(c_NN, inst, true);
        res.phase2_NN.add(s_NN.objective_value, s_NN.path);

        // GCa
        std::vector<int> c_GCa = solver.greedyCyclePhaseOne(inst, start_node, false);
        res.phase1_GCa.add(getPathLength(inst, c_GCa), c_GCa);
        solver.phaseTwo(inst, c_GCa);
        Solution s_GCa(c_GCa, inst, true);
        res.phase2_GCa.add(s_GCa.objective_value, s_GCa.path);

        // GC
        std::vector<int> c_GC = solver.greedyCyclePhaseOne(inst, start_node, true);
        res.phase1_GC.add(getPathLength(inst, c_GC), c_GC);
        solver.phaseTwo(inst, c_GC);
        Solution s_GC(c_GC, inst, true);
        res.phase2_GC.add(s_GC.objective_value, s_GC.path);

        // Reg2
        std::vector<int> c_Reg2 = solver.regretHeuristicPhaseOne(inst, start_node, true);
        res.phase1_Reg2.add(getPathLength(inst, c_Reg2), c_Reg2);
        solver.phaseTwo(inst, c_Reg2);
        Solution s_Reg2(c_Reg2, inst, true);
        res.phase2_Reg2.add(s_Reg2.objective_value, s_Reg2.path);

        // WReg2
        std::vector<int> c_WReg2 = solver.weightedRegretHeuristicPhaseOne(inst, start_node, true);
        res.phase1_WReg2.add(getPathLength(inst, c_WReg2), c_WReg2);
        solver.phaseTwo(inst, c_WReg2);
        Solution s_WReg2(c_WReg2, inst, true);
        res.phase2_WReg2.add(s_WReg2.objective_value, s_WReg2.path);
    }
    return res;
}

// Funkcja pomocnicza do zapisu CSV z trasami (dla Pythona)
void saveRouteToCSV(const std::string& filename, const std::vector<int>& route) {
    std::ofstream file(filename);
    if (!file.is_open()) return;
    for (size_t i = 0; i < route.size(); ++i) {
        file << route[i];
        if (i != route.size() - 1) file << ",";
    }
    file.close();
}

void saveResultsToCSV(const std::string& filename, const InstanceResults& resA, const InstanceResults& resB) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Nie mozna utworzyc pliku z wynikami!" << std::endl;
        return;
    }

    const char sep = ';';

    // TABELA 1 (długość ścieżki po I fazie)
    file << "DLUGOSC SCIEZKI PO I FAZIE\n";
    file << sep << "Instancja A" << sep << "Instancja B\n";
    file << "NNa" << sep << resA.phase1_NNa.toString() << sep << resB.phase1_NNa.toString() << "\n";
    file << "NN" << sep << resA.phase1_NN.toString() << sep << resB.phase1_NN.toString() << "\n";
    file << "GCa" << sep << resA.phase1_GCa.toString() << sep << resB.phase1_GCa.toString() << "\n";
    file << "GC" << sep << resA.phase1_GC.toString() << sep << resB.phase1_GC.toString() << "\n";
    file << "Reg2" << sep << resA.phase1_Reg2.toString() << sep << resB.phase1_Reg2.toString() << "\n";
    file << "WReg2" << sep << resA.phase1_WReg2.toString() << sep << resB.phase1_WReg2.toString() << "\n";
    
    file << "\n\n";

    // TABELA 2 (statystyki po II fazie)
    file << "STATYSTYKI (srednia (min-max))\n";
    file << "Algorytm" << sep << "Instancja A" << sep << "Instancja B\n";
    file << "Losowe rozwiazanie" << sep << resA.phase2_Rand.toString() << sep << resB.phase2_Rand.toString() << "\n";
    file << "NNa" << sep << resA.phase2_NNa.toString() << sep << resB.phase2_NNa.toString() << "\n";
    file << "NN" << sep << resA.phase2_NN.toString() << sep << resB.phase2_NN.toString() << "\n";
    file << "GCa" << sep << resA.phase2_GCa.toString() << sep << resB.phase2_GCa.toString() << "\n";
    file << "GC" << sep << resA.phase2_GC.toString() << sep << resB.phase2_GC.toString() << "\n";
    file << "Reg2" << sep << resA.phase2_Reg2.toString() << sep << resB.phase2_Reg2.toString() << "\n";
    file << "WReg2" << sep << resA.phase2_WReg2.toString() << sep << resB.phase2_WReg2.toString() << "\n";
    
    file.close();
}

int main() {
    try {
        std::filesystem::create_directory("results");

        std::cout << "Wczytywanie instancji..." << std::endl;
        Instance instA("data/TSPA.csv");
        Instance instB("data/TSPB.csv");
        
        std::cout << "Uruchamianie eksperymentow dla Instancji A..." << std::endl;
        InstanceResults resA = runAllExperiments(instA);

        std::cout << "Uruchamianie eksperymentow dla Instancji B..." << std::endl;
        InstanceResults resB = runAllExperiments(instB);

        std::cout << "Zapisywanie wynikow do results/wyniki_eksperymentow.csv..." << std::endl;
        saveResultsToCSV("results/wyniki_eksperymentow.csv", resA, resB);

        // Zapis wszystkich najlepszych wektorów dla Pythona
        std::cout << "Zapis wektorow do katalogu results/ ..." << std::endl;
        
        // Instancja A
        saveRouteToCSV("results/route_A_Rand.csv", resA.phase2_Rand.best_cycle);
        saveRouteToCSV("results/route_A_NNa.csv", resA.phase2_NNa.best_cycle);
        saveRouteToCSV("results/route_A_NN.csv", resA.phase2_NN.best_cycle);
        saveRouteToCSV("results/route_A_GCa.csv", resA.phase2_GCa.best_cycle);
        saveRouteToCSV("results/route_A_GC.csv", resA.phase2_GC.best_cycle);
        saveRouteToCSV("results/route_A_Reg2.csv", resA.phase2_Reg2.best_cycle);
        saveRouteToCSV("results/route_A_WReg2.csv", resA.phase2_WReg2.best_cycle);

        // Instancja B
        saveRouteToCSV("results/route_B_Rand.csv", resB.phase2_Rand.best_cycle);
        saveRouteToCSV("results/route_B_NNa.csv", resB.phase2_NNa.best_cycle);
        saveRouteToCSV("results/route_B_NN.csv", resB.phase2_NN.best_cycle);
        saveRouteToCSV("results/route_B_GCa.csv", resB.phase2_GCa.best_cycle);
        saveRouteToCSV("results/route_B_GC.csv", resB.phase2_GC.best_cycle);
        saveRouteToCSV("results/route_B_Reg2.csv", resB.phase2_Reg2.best_cycle);
        saveRouteToCSV("results/route_B_WReg2.csv", resB.phase2_WReg2.best_cycle);

        std::cout << "Gotowe! Uruchom skrypt w Pythonie, aby wygenerowac wykresy." << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "Blad: " << e.what() << std::endl;
    }
    return 0;
}