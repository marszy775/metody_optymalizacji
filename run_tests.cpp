#include "instance.hpp"
#include "heuristics.hpp"
#include <iostream>
#include <fstream>
#include <limits>
#include <vector>
#include <string>
#include <sstream>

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
        if (val < min_val) {
            min_val = val;
        }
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

    std::string cycleToString() const {
        if (best_cycle.empty()) return "";
        std::ostringstream oss;
        for (size_t i = 0; i < best_cycle.size(); ++i) {
            oss << best_cycle[i];
            if (i != best_cycle.size() - 1) oss << ",";
        }
        return oss.str();
    }
};

// Funkcja pomocnicza do obliczania samej długości ścieżki po I fazie
int getPathLength(const Instance& inst, const std::vector<int>& cycle) {
    if (cycle.empty()) return 0;
    int dist = 0;
    for (size_t i = 0; i < cycle.size(); ++i) {
        dist += inst.distance_matrix[cycle[i]][cycle[(i + 1) % cycle.size()]];
    }
    return dist;
}

// Przy dodaniu nowych heurystyk tu trzeba dodać kolejne Stats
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
        std::vector<int> cycle_Rand = solver.randomSolution(inst);
        res.phase2_Rand.add(solver.calculateObjective(inst, cycle_Rand), cycle_Rand);

        // NNa
        std::vector<int> cycle_NNa = solver.nearestNeighborPhaseOne(inst, start_node, false);
        res.phase1_NNa.add(getPathLength(inst, cycle_NNa), cycle_NNa);
        solver.phaseTwo(inst, cycle_NNa);
        res.phase2_NNa.add(solver.calculateObjective(inst, cycle_NNa), cycle_NNa);

        // NN
        std::vector<int> cycle_NN = solver.nearestNeighborPhaseOne(inst, start_node, true);
        res.phase1_NN.add(getPathLength(inst, cycle_NN), cycle_NN);
        solver.phaseTwo(inst, cycle_NN);
        res.phase2_NN.add(solver.calculateObjective(inst, cycle_NN), cycle_NN);

        // GCa
        std::vector<int> cycle_GCa = solver.greedyCyclePhaseOne(inst, start_node, false);
        res.phase1_GCa.add(getPathLength(inst, cycle_GCa), cycle_GCa);
        solver.phaseTwo(inst, cycle_GCa);
        res.phase2_GCa.add(solver.calculateObjective(inst, cycle_GCa), cycle_GCa);

        // GC
        std::vector<int> cycle_GC = solver.greedyCyclePhaseOne(inst, start_node, true);
        res.phase1_GC.add(getPathLength(inst, cycle_GC), cycle_GC);
        solver.phaseTwo(inst, cycle_GC);
        res.phase2_GC.add(solver.calculateObjective(inst, cycle_GC), cycle_GC);

        // 2-Regret (2-żal)
        std::vector<int> cycle_Reg2 = solver.regretHeuristicPhaseOne(inst, start_node, true);
        res.phase1_Reg2.add(getPathLength(inst, cycle_Reg2), cycle_Reg2);
        solver.phaseTwo(inst, cycle_Reg2);
        res.phase2_Reg2.add(solver.calculateObjective(inst, cycle_Reg2), cycle_Reg2);

        // Weighted 2-Regret (Ważony 2-żal)
        std::vector<int> cycle_WReg2 = solver.weightedRegretHeuristicPhaseOne(inst, start_node, true);
        res.phase1_WReg2.add(getPathLength(inst, cycle_WReg2), cycle_WReg2);
        solver.phaseTwo(inst, cycle_WReg2);
        res.phase2_WReg2.add(solver.calculateObjective(inst, cycle_WReg2), cycle_WReg2);
    }

    return res;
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

    // TABELA 2 (statystyki)
    file << "STATYSTYKI (srednia (min-max))\n";
    file << "Algorytm" << sep << "Instancja A" << sep << "Instancja B\n";
    file << "Losowe rozwiazanie" << sep << resA.phase2_Rand.toString() << sep << resB.phase2_Rand.toString() << "\n";
    file << "NNa" << sep << resA.phase2_NNa.toString() << sep << resB.phase2_NNa.toString() << "\n";
    file << "NN" << sep << resA.phase2_NN.toString() << sep << resB.phase2_NN.toString() << "\n";
    file << "GCa" << sep << resA.phase2_GCa.toString() << sep << resB.phase2_GCa.toString() << "\n";
    file << "GC" << sep << resA.phase2_GC.toString() << sep << resB.phase2_GC.toString() << "\n";
    file << "Reg2" << sep << resA.phase2_Reg2.toString() << sep << resB.phase2_Reg2.toString() << "\n";
    file << "WReg2" << sep << resA.phase2_WReg2.toString() << sep << resB.phase2_WReg2.toString() << "\n";
    
    file << "\n\n";

    // TABELA 3 (najlepsze cykle)
    file << "NAJLEPSZE CYKLE\n";
    file << "Algorytm" << sep << "Instancja A" << sep << "Instancja B\n";
    file << "Losowe rozwiazanie" << sep << resA.phase2_Rand.cycleToString() << sep << resB.phase2_Rand.cycleToString() << "\n";
    file << "NNa" << sep << resA.phase2_NNa.cycleToString() << sep << resB.phase2_NNa.cycleToString() << "\n";
    file << "NN" << sep << resA.phase2_NN.cycleToString() << sep << resB.phase2_NN.cycleToString() << "\n";
    file << "GCa" << sep << resA.phase2_GCa.cycleToString() << sep << resB.phase2_GCa.cycleToString() << "\n";
    file << "GC" << sep << resA.phase2_GC.cycleToString() << sep << resB.phase2_GC.cycleToString() << "\n";
    file << "Reg2" << sep << resA.phase2_Reg2.cycleToString() << sep << resB.phase2_Reg2.cycleToString() << "\n";
    file << "WReg2" << sep << resA.phase2_WReg2.cycleToString() << sep << resB.phase2_WReg2.cycleToString() << "\n";
    file.close();
    std::cout << "Zapisano wyniki do pliku: " << filename << std::endl;
}

int main() {
    try {
        Instance instA("TSPA.csv");
        Instance instB("TSPB.csv");
        
        std::cout << "Uruchamianie eksperymentow dla Instancji A" << std::endl;
        InstanceResults resA = runAllExperiments(instA);

        std::cout << "Uruchamianie eksperymentow dla Instancji B" << std::endl;
        InstanceResults resB = runAllExperiments(instB);

        std::cout << "Generowanie tabel z wynikami..." << std::endl;
        saveResultsToCSV("wyniki_eksperymentow.csv", resA, resB);

    } catch (const std::exception& e) {
        std::cerr << "Blad: " << e.what() << std::endl;
    }

    return 0;
}