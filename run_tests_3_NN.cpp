#include "instance.hpp"
#include "heuristics.hpp"
#include "solution.hpp"
#include "localsearch3.hpp"
#include <iostream>
#include <fstream>
#include <limits>
#include <vector>
#include <string>
#include <chrono>
#include <filesystem>

// Uproszczona struktura - nie zapisujemy ścieżek, interesują nas tylko wyniki liczbowe
struct SimpleStats {
    int min_val = std::numeric_limits<int>::max();
    int max_val = std::numeric_limits<int>::min();
    long long sum = 0;
    int count = 0;

    void add(int val) {
        if (val > max_val) max_val = val;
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

// Funkcja mierząca czas i zwracająca tylko zysk
template<typename Func>
std::pair<int, double> measureTimeObj(Func func) {
    auto start = std::chrono::high_resolution_clock::now();
    Solution result = func();
    auto end = std::chrono::high_resolution_clock::now();
    double time_ms = std::chrono::duration<double, std::milli>(end - start).count();
    return {result.objective_value, time_ms};
}

struct NNResults {
    std::vector<int> k_values;
    // Indeksowanie: [k_index][start_type: 0-Rand, 1-Reg2][algo: 0-Cand, 1-LMCand]
    std::vector<std::vector<std::vector<SimpleStats>>> stats;
    std::vector<std::vector<std::vector<double>>> times;
};

NNResults runNNExperiments(const Instance& inst, const std::vector<int>& k_values) {
    Heuristics heur;
    NNResults res;
    res.k_values = k_values;
    int num_k = k_values.size();
    
    // Inicjalizacja wektorów na wyniki
    res.stats.resize(num_k, std::vector<std::vector<SimpleStats>>(2, std::vector<SimpleStats>(2)));
    res.times.resize(num_k, std::vector<std::vector<double>>(2, std::vector<double>(2, 0.0)));

    const int NUM_RUNS = 100;

    std::cout << "--- Rozpoczynam Eksperyment Kandydacki (100 iteracji dla kazdego k) ---" << std::endl;

    for (int k_idx = 0; k_idx < num_k; ++k_idx) {
        int k = k_values[k_idx];
        std::cout << "Badanie k = " << k << "..." << std::endl;
        
        // Prekalkulacja dla aktualnego k
        auto nearest_neighbors = LocalSearchTask3::precomputeNearestNeighbors(inst, k);

        for (int i = 0; i < NUM_RUNS; ++i) {
            int start_node = i % inst.size;
            
            Solution start_random(heur.randomSolution(inst), inst, true);
            Solution start_best(heur.regretHeuristicPhaseOne(inst, start_node, true), inst, true); 
            
            Solution starts[2] = {start_random, start_best};

            for (int s = 0; s < 2; ++s) { // 0: Rand, 1: Reg2
                // Steepest Kandydackie
                auto [obj_cand, t_cand] = measureTimeObj([&]() { return LocalSearchTask3::steepestCandidate(starts[s], inst, nearest_neighbors); });
                res.stats[k_idx][s][0].add(obj_cand);
                res.times[k_idx][s][0] += t_cand;

                // Steepest LM + Kandydackie
                auto [obj_lmcand, t_lmcand] = measureTimeObj([&]() { return LocalSearchTask3::steepestWithLMCandidate(starts[s], inst, nearest_neighbors); });
                res.stats[k_idx][s][1].add(obj_lmcand);
                res.times[k_idx][s][1] += t_lmcand;
            }
        }
    }
    return res;
}

void saveNNResultsToCSV(const std::string& filename, const NNResults& resA, const NNResults& resB) {
    std::ofstream file(filename);
    if (!file.is_open()) return;

    const char sep = ';';
    const int NUM_RUNS = 100;
    
    file << "EKSPERYMENT: LICZBA ROZWAZANYCH NAJBLIZSZYCH SASIADOW (k)\n";
    file << "Kombinacja" << sep << "k" << sep 
         << "Instancja A Zysk" << sep << "Instancja A Czas [ms]" << sep 
         << "Instancja B Zysk" << sep << "Instancja B Czas [ms]\n";

    std::string starts[] = {"Start Losowy", "Start Reg2"};
    std::string algos[] = {"Steepest Kandydackie", "Steepest LM + Kandydackie"};

    for (int s = 0; s < 2; ++s) {
        for (int algo = 0; algo < 2; ++algo) {
            for (size_t k_idx = 0; k_idx < resA.k_values.size(); ++k_idx) {
                int k = resA.k_values[k_idx];
                std::string combo = starts[s] + " + " + algos[algo];
                double timeA = resA.times[k_idx][s][algo] / NUM_RUNS;
                double timeB = resB.times[k_idx][s][algo] / NUM_RUNS;
                
                file << combo << sep << k << sep 
                     << resA.stats[k_idx][s][algo].toString() << sep << timeA << sep
                     << resB.stats[k_idx][s][algo].toString() << sep << timeB << "\n";
            }
        }
    }
    file.close();
}

int main() {
    try {
        std::filesystem::create_directory("results");

        std::cout << "Wczytywanie instancji z folderu data/..." << std::endl;
        Instance instA("data/TSPA.csv");
        Instance instB("data/TSPB.csv");
        
        std::vector<int> k_values = {5, 10, 15, 20, 25};

        std::cout << "\n===== INSTANCJA A =====" << std::endl;
        NNResults resA = runNNExperiments(instA, k_values);

        std::cout << "\n===== INSTANCJA B =====" << std::endl;
        NNResults resB = runNNExperiments(instB, k_values);

        std::cout << "\nZapisywanie wynikow do results/wyniki_ls3_NN.csv..." << std::endl;
        saveNNResultsToCSV("results/wyniki_ls3_NN.csv", resA, resB);

        std::cout << "Gotowe! Wyniki znajduja sie w pliku results/wyniki_ls3_NN.csv" << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "Blad: " << e.what() << std::endl;
    }
    return 0;
}