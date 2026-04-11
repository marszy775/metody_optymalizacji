#include "instance.hpp"
#include "heuristics.hpp"
#include "solution.hpp"
#include "localsearch.hpp"
#include <iostream>
#include <fstream>
#include <limits>
#include <vector>
#include <string>
#include <sstream>
#include <filesystem>
#include <chrono>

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

struct LSResults {
    // [Start_typ: 0-Rand, 1-Reg2][Steepest/Greedy][Wezly/Krawedzie]
    Stats stats[2][2][2]; 
    double times[2][2][2] = {0};
    Stats random_walk;
    double max_time = 0;
};

LSResults runLab2Experiments(const Instance& inst) {
    Heuristics heur;
    std::mt19937 rng(42);
    const int NUM_RUNS = 100; // Zgodnie z poleceniem
    LSResults res;

    std::cout << "--- Rozpoczynam Lokalne Przeszukiwanie (100 iteracji) ---" << std::endl;
    for (int i = 0; i < NUM_RUNS; ++i) {
        int start_node = i % inst.size;
        
        // Zmiana na standardowy Reg2 wg Twoich wytycznych
        Solution start_random(heur.randomSolution(inst), inst, true);
        Solution start_best(heur.regretHeuristicPhaseOne(inst, start_node, true), inst, true); 
        
        Solution starts[2] = {start_random, start_best};

        for (int s = 0; s < 2; ++s) { // 0: Losowe, 1: Reg2
            for (int neigh = 1; neigh <= 2; ++neigh) { // 1: Węzły, 2: Krawędzie
                // Steepest (indeks 0)
                auto [res_steep, t_steep] = measureTime([&]() { return LocalSearch::steepest(starts[s], inst, neigh); });
                res.stats[s][0][neigh-1].add(res_steep.objective_value, res_steep.path);
                res.times[s][0][neigh-1] += t_steep;

                // Greedy (indeks 1)
                auto [res_greedy, t_greedy] = measureTime([&]() { return LocalSearch::greedy(starts[s], inst, neigh, rng); });
                res.stats[s][1][neigh-1].add(res_greedy.objective_value, res_greedy.path);
                res.times[s][1][neigh-1] += t_greedy;
            }
        }
        
        if ((i + 1) % 25 == 0) {
            std::cout << "Ukonczono " << i + 1 << " / " << NUM_RUNS << " iteracji." << std::endl;
        }
    }

    // Szukanie maksymalnego średniego czasu z LS dla Random Walk
    for (int s = 0; s < 2; ++s) {
        for (int algo = 0; algo < 2; ++algo) {
            for (int neigh = 0; neigh < 2; ++neigh) {
                double avg_time = res.times[s][algo][neigh] / NUM_RUNS;
                if (avg_time > res.max_time) {
                    res.max_time = avg_time;
                }
            }
        }
    }

    std::cout << "Najdluzszy sredni czas LS: " << res.max_time << " ms. Uruchamiam Random Walk (100 iteracji)." << std::endl;

    for (int i = 0; i < NUM_RUNS; ++i) {
        Solution start_random(heur.randomSolution(inst), inst, true);
        Solution res_rw = LocalSearch::randomWalk(start_random, inst, 2, rng, res.max_time); 
        res.random_walk.add(res_rw.objective_value, res_rw.path);
    }

    return res;
}

void saveLab2ResultsToCSV(const std::string& filename, const LSResults& resA, const LSResults& resB) {
    std::ofstream file(filename);
    if (!file.is_open()) return;

    const char sep = ';';
    const int NUM_RUNS = 100;
    
    file << "WYNIKI LOKALNEGO PRZESZUKIWANIA\n";
    file << "Kombinacja" << sep << "Instancja A Zysk (srednia (min-max))" << sep << "Instancja A Czas [ms]" << sep 
         << "Instancja B Zysk (srednia (min-max))" << sep << "Instancja B Czas [ms]\n";

    std::string starts[] = {"Start Losowy", "Start Reg2"};
    std::string algos[] = {"Steepest", "Greedy"};
    std::string neighs[] = {"Wezly", "Krawedzie"};

    for (int s = 0; s < 2; ++s) {
        for (int algo = 0; algo < 2; ++algo) {
            for (int neigh = 0; neigh < 2; ++neigh) {
                std::string combo = starts[s] + " + " + algos[algo] + " + " + neighs[neigh];
                double timeA = resA.times[s][algo][neigh] / NUM_RUNS;
                double timeB = resB.times[s][algo][neigh] / NUM_RUNS;
                
                file << combo << sep 
                     << resA.stats[s][algo][neigh].toString() << sep << timeA << sep
                     << resB.stats[s][algo][neigh].toString() << sep << timeB << "\n";
            }
        }
    }

    file << "Random Walk" << sep 
         << resA.random_walk.toString() << sep << resA.max_time << sep
         << resB.random_walk.toString() << sep << resB.max_time << "\n";

    file.close();
}

int main() {
    try {
        std::filesystem::create_directory("results");

        std::cout << "Wczytywanie instancji z folderu data/..." << std::endl;
        Instance instA("data/TSPA.csv");
        Instance instB("data/TSPB.csv");
        
        std::cout << "\n===== INSTANCJA A =====" << std::endl;
        LSResults resA = runLab2Experiments(instA);

        std::cout << "\n===== INSTANCJA B =====" << std::endl;
        LSResults resB = runLab2Experiments(instB);

        std::cout << "\nZapisywanie wynikow do results/wyniki_ls.csv..." << std::endl;
        saveLab2ResultsToCSV("results/wyniki_ls.csv", resA, resB);

        std::cout << "Zapis wszystkich wektorow do katalogu results/ dla wizualizacji..." << std::endl;
        
        // Zapis wszystkich 8 kombinacji + RW dla A
        saveRouteToCSV("results/route_A_Steep_Rand_Wezly.csv", resA.stats[0][0][0].best_cycle);
        saveRouteToCSV("results/route_A_Steep_Rand_Krawedzie.csv", resA.stats[0][0][1].best_cycle);
        saveRouteToCSV("results/route_A_Steep_Reg2_Wezly.csv", resA.stats[1][0][0].best_cycle);
        saveRouteToCSV("results/route_A_Steep_Reg2_Krawedzie.csv", resA.stats[1][0][1].best_cycle);
        saveRouteToCSV("results/route_A_Greedy_Rand_Wezly.csv", resA.stats[0][1][0].best_cycle);
        saveRouteToCSV("results/route_A_Greedy_Rand_Krawedzie.csv", resA.stats[0][1][1].best_cycle);
        saveRouteToCSV("results/route_A_Greedy_Reg2_Wezly.csv", resA.stats[1][1][0].best_cycle);
        saveRouteToCSV("results/route_A_Greedy_Reg2_Krawedzie.csv", resA.stats[1][1][1].best_cycle);
        saveRouteToCSV("results/route_A_RandomWalk.csv", resA.random_walk.best_cycle);

        // Zapis wszystkich 8 kombinacji + RW dla B
        saveRouteToCSV("results/route_B_Steep_Rand_Wezly.csv", resB.stats[0][0][0].best_cycle);
        saveRouteToCSV("results/route_B_Steep_Rand_Krawedzie.csv", resB.stats[0][0][1].best_cycle);
        saveRouteToCSV("results/route_B_Steep_Reg2_Wezly.csv", resB.stats[1][0][0].best_cycle);
        saveRouteToCSV("results/route_B_Steep_Reg2_Krawedzie.csv", resB.stats[1][0][1].best_cycle);
        saveRouteToCSV("results/route_B_Greedy_Rand_Wezly.csv", resB.stats[0][1][0].best_cycle);
        saveRouteToCSV("results/route_B_Greedy_Rand_Krawedzie.csv", resB.stats[0][1][1].best_cycle);
        saveRouteToCSV("results/route_B_Greedy_Reg2_Wezly.csv", resB.stats[1][1][0].best_cycle);
        saveRouteToCSV("results/route_B_Greedy_Reg2_Krawedzie.csv", resB.stats[1][1][1].best_cycle);
        saveRouteToCSV("results/route_B_RandomWalk.csv", resB.random_walk.best_cycle);

        std::cout << "Gotowe! Uruchom skrypt w Pythonie: python wizualizacja.py" << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "Blad: " << e.what() << std::endl;
    }
    return 0;
}