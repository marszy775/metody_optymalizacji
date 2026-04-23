#include "instance.hpp"
#include "heuristics.hpp"
#include "solution.hpp"
#include "localsearch.hpp"
#include "localsearch3.hpp"
#include <iostream>
#include <fstream>
#include <limits>
#include <vector>
#include <string>
#include <chrono>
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
};

template<typename Func>
std::pair<Solution, double> measureTime(Func func) {
    auto start = std::chrono::high_resolution_clock::now();
    Solution result = func();
    auto end = std::chrono::high_resolution_clock::now();
    double time_ms = std::chrono::duration<double, std::milli>(end - start).count();
    return {result, time_ms};
}

void saveRouteToCSV(const std::string& filename, const std::vector<int>& route) {
    std::ofstream file(filename);
    if (!file.is_open()) return;
    for (size_t i = 0; i < route.size(); ++i) {
        file << route[i];
        if (i != route.size() - 1) file << ",";
    }
    file.close();
}

struct Task3Results {
    // Zmienione na 4 algorytmy: 0-Standard, 1-LM, 2-Candidate, 3-LM+Candidate
    Stats stats[2][4]; 
    double times[2][4] = {0};
};

Task3Results runLab3Experiments(const Instance& inst) {
    Heuristics heur;
    Task3Results res;
    const int NUM_RUNS = 100;

    std::cout << "Precomputacja ruchow kandydackich (10 NN)..." << std::endl;
    auto nearest_neighbors = LocalSearchTask3::precomputeNearestNeighbors(inst, 10);

    std::cout << "--- Rozpoczynam Eksperymenty Zadania 3 (100 iteracji) ---" << std::endl;
    for (int i = 0; i < NUM_RUNS; ++i) {
        int start_node = i % inst.size;
        
        Solution start_random(heur.randomSolution(inst), inst, true);
        Solution start_best(heur.regretHeuristicPhaseOne(inst, start_node, true), inst, true); 
        
        Solution starts[2] = {start_random, start_best};

        for (int s = 0; s < 2; ++s) { // 0: Rand, 1: Reg2
            // Punkt odniesienia: Standard Steepest z wymianą krawędzi
            auto [res_std, t_std] = measureTime([&]() { return LocalSearch::steepest(starts[s], inst, 2); });
            res.stats[s][0].add(res_std.objective_value, res_std.path);
            res.times[s][0] += t_std;

            // Zastosowanie Listy Ruchów (LM)
            auto [res_lm, t_lm] = measureTime([&]() { return LocalSearchTask3::steepestWithLM(starts[s], inst); });
            res.stats[s][1].add(res_lm.objective_value, res_lm.path);
            res.times[s][1] += t_lm;

            // Zastosowanie Ruchów Kandydackich
            auto [res_cand, t_cand] = measureTime([&]() { return LocalSearchTask3::steepestCandidate(starts[s], inst, nearest_neighbors); });
            res.stats[s][2].add(res_cand.objective_value, res_cand.path);
            res.times[s][2] += t_cand;

            // Połączenie: LM + Ruchy Kandydackie
            auto [res_lmcand, t_lmcand] = measureTime([&]() { return LocalSearchTask3::steepestWithLMCandidate(starts[s], inst, nearest_neighbors); });
            res.stats[s][3].add(res_lmcand.objective_value, res_lmcand.path);
            res.times[s][3] += t_lmcand;
        }
        
        if ((i + 1) % 25 == 0) {
            std::cout << "Ukonczono " << i + 1 << " / " << NUM_RUNS << " iteracji." << std::endl;
        }
    }

    return res;
}

void saveLab3ResultsToCSV(const std::string& filename, const Task3Results& resA, const Task3Results& resB) {
    std::ofstream file(filename);
    if (!file.is_open()) return;

    const char sep = ';';
    const int NUM_RUNS = 100;
    
    file << "WYNIKI ZADANIA 3\n";
    file << "Kombinacja" << sep << "Instancja A Zysk" << sep << "Instancja A Czas [ms]" << sep 
         << "Instancja B Zysk" << sep << "Instancja B Czas [ms]\n";

    std::string starts[] = {"Start Losowy", "Start Reg2"};
    std::string algos[] = {"Steepest Bez Opcji", "Steepest z LM", "Steepest Kandydackie", "Steepest LM + Kandydackie"};

    for (int s = 0; s < 2; ++s) {
        for (int algo = 0; algo < 4; ++algo) {
            std::string combo = starts[s] + " + " + algos[algo];
            double timeA = resA.times[s][algo] / NUM_RUNS;
            double timeB = resB.times[s][algo] / NUM_RUNS;
            
            file << combo << sep 
                 << resA.stats[s][algo].toString() << sep << timeA << sep
                 << resB.stats[s][algo].toString() << sep << timeB << "\n";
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
        
        std::cout << "\n===== INSTANCJA A =====" << std::endl;
        Task3Results resA = runLab3Experiments(instA);

        std::cout << "\n===== INSTANCJA B =====" << std::endl;
        Task3Results resB = runLab3Experiments(instB);

        std::cout << "\nZapisywanie wynikow do results/wyniki_ls3.csv..." << std::endl;
        saveLab3ResultsToCSV("results/wyniki_ls3.csv", resA, resB);

        // Zapis wektorów do wizualizacji dla instancji A
        saveRouteToCSV("results/route_A_Zad3_Rand_Std.csv", resA.stats[0][0].best_cycle);
        saveRouteToCSV("results/route_A_Zad3_Rand_LM.csv", resA.stats[0][1].best_cycle);
        saveRouteToCSV("results/route_A_Zad3_Rand_Cand.csv", resA.stats[0][2].best_cycle);
        saveRouteToCSV("results/route_A_Zad3_Rand_LMCand.csv", resA.stats[0][3].best_cycle);
        
        // Zapis wektorów do wizualizacji dla instancji B
        saveRouteToCSV("results/route_B_Zad3_Rand_Std.csv", resB.stats[0][0].best_cycle);
        saveRouteToCSV("results/route_B_Zad3_Rand_LM.csv", resB.stats[0][1].best_cycle);
        saveRouteToCSV("results/route_B_Zad3_Rand_Cand.csv", resB.stats[0][2].best_cycle);
        saveRouteToCSV("results/route_B_Zad3_Rand_LMCand.csv", resB.stats[0][3].best_cycle);

        std::cout << "Gotowe! Uruchom skrypt w Pythonie: python wizualizacja.py" << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "Blad: " << e.what() << std::endl;
    }
    return 0;
}