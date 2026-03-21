#ifndef HEURISTICS_HPP
#define HEURISTICS_HPP

#include "instance.hpp"
#include <vector>
#include <random>
#include <numeric>
#include <algorithm>

class Heuristics {
private:
    std::mt19937 rng;

public:
    Heuristics(int seed = 42) : rng(seed) {}

    int calculateObjective(const Instance& inst, const std::vector<int>& cycle) {
        if (cycle.empty()) return 0;
        int total_dist = 0;
        int total_profit = 0;
        for (size_t i = 0; i < cycle.size(); ++i) {
            int current = cycle[i];
            int next = cycle[(i + 1) % cycle.size()];
            total_dist += inst.distance_matrix[current][next];
            total_profit += inst.profits[current];
        }
        return total_profit - total_dist;
    }

    // Losowe rozwiązanie
    std::vector<int> randomSolution(const Instance& inst) {
        std::uniform_int_distribution<int> dist_k(1, inst.size);
        int k = dist_k(rng);
        
        std::vector<int> all_vertices(inst.size);
        std::iota(all_vertices.begin(), all_vertices.end(), 0);
        std::shuffle(all_vertices.begin(), all_vertices.end(), rng);
        
        return std::vector<int>(all_vertices.begin(), all_vertices.begin() + k);
    }

    // NN - Faza I
    std::vector<int> nearestNeighborPhaseOne(const Instance& inst, int start_node, bool consider_profit) {
        std::vector<int> cycle = {start_node};
        std::vector<bool> visited(inst.size, false);
        visited[start_node] = true;

        while (cycle.size() < inst.size) {
            int last_node = cycle.back();
            int best_next = -1;
            double best_score = std::numeric_limits<double>::infinity();

            for (int i = 0; i < inst.size; ++i) {
                if (!visited[i]) {
                    double score = inst.distance_matrix[last_node][i];
                    if (consider_profit) {
                        score -= inst.profits[i];
                    }
                    if (score < best_score) {
                        best_score = score;
                        best_next = i;
                    }
                }
            }
            cycle.push_back(best_next);
            visited[best_next] = true;
        }
        return cycle;
    }

    // GC - Faza I
    std::vector<int> greedyCyclePhaseOne(const Instance& inst, int start_node, bool consider_profit) {
        std::vector<int> cycle = {start_node};
        std::vector<bool> visited(inst.size, false);
        visited[start_node] = true;

        int best_second = -1;
        int min_dist = std::numeric_limits<int>::max();
        for(int i=0; i<inst.size; ++i){
            if(i != start_node && inst.distance_matrix[start_node][i] < min_dist) {
                min_dist = inst.distance_matrix[start_node][i];
                best_second = i;
            }
        }
        cycle.push_back(best_second);
        visited[best_second] = true;

        while (cycle.size() < inst.size) {
            int best_node = -1;
            int best_insert_pos = -1;
            double best_score = std::numeric_limits<double>::infinity();

            for (int i = 0; i < inst.size; ++i) {
                if (!visited[i]) {
                    for (size_t pos = 0; pos < cycle.size(); ++pos) {
                        int prev = cycle[pos];
                        int next = cycle[(pos + 1) % cycle.size()];
                        double score = inst.distance_matrix[prev][i] + inst.distance_matrix[i][next] - inst.distance_matrix[prev][next];
                        
                        if (consider_profit) {
                            score -= inst.profits[i];
                        }

                        if (score < best_score) {
                            best_score = score;
                            best_node = i;
                            best_insert_pos = pos + 1;
                        }
                    }
                }
            }
            cycle.insert(cycle.begin() + best_insert_pos, best_node);
            visited[best_node] = true;
        }
        return cycle;
    }

    // Faza II (usuwanie wierzchołka dającego największą poprawę)
    void phaseTwo(const Instance& inst, std::vector<int>& cycle) {
        bool improvement = true;
        while (improvement && cycle.size() > 3) {
            improvement = false;
            int best_delta = 0;
            auto best_it = cycle.end();

            for (auto it = cycle.begin(); it != cycle.end(); ++it) {
                int curr = *it;
                int prev_idx = (it - cycle.begin() == 0) ? cycle.size() - 1 : (it - cycle.begin() - 1);
                int next_idx = (it - cycle.begin() == cycle.size() - 1) ? 0 : (it - cycle.begin() + 1);
                
                int prev = cycle[prev_idx];
                int next = cycle[next_idx];

                int delta = inst.distance_matrix[prev][next] 
                          - inst.distance_matrix[prev][curr] 
                          - inst.distance_matrix[curr][next] 
                          + inst.profits[curr];

                if (delta < best_delta) {
                    best_delta = delta;
                    best_it = it;
                    improvement = true;
                }
            }

            if (improvement) {
                cycle.erase(best_it);
            }
        }
    }

    // 2-żal - funkcja dla heurystyki podstawowej i ważonej
    std::vector<int> weightedRegretHeuristicPhaseOne(const Instance& inst, int start_node, bool consider_profit, double weight_regret, double weight_cost) {
        std::vector<int> cycle = {start_node};
        std::vector<bool> visited(inst.size, false);
        visited[start_node] = true;

        // Krok 1: Wybierz najbliższy wierzchołek i stwórz z nim niepełny cykl (tak jak w GC)
        int best_second = -1;
        int min_dist = std::numeric_limits<int>::max();
        for(int i = 0; i < inst.size; ++i) {
            if(!visited[i] && inst.distance_matrix[start_node][i] < min_dist) {
                min_dist = inst.distance_matrix[start_node][i];
                best_second = i;
            }
        }
        cycle.push_back(best_second);
        visited[best_second] = true;

        // Krok 2: Rozbudowuj cykl, aż odwiedzisz wszystkie wierzchołki
        while (cycle.size() < inst.size) {
            int best_node = -1;
            int best_insert_pos = -1;
            double max_score = -std::numeric_limits<double>::infinity();

            for (int i = 0; i < inst.size; ++i) {
                if (!visited[i]) {
                    double best_cost = std::numeric_limits<double>::infinity();
                    double second_best_cost = std::numeric_limits<double>::infinity();
                    int best_pos = -1;

                    // Oceniamy każde możliwe miejsce wstawienia
                    for (size_t pos = 0; pos < cycle.size(); ++pos) {
                        int prev = cycle[pos];
                        int next = cycle[(pos + 1) % cycle.size()];
                        
                        double cost = inst.distance_matrix[prev][i] + inst.distance_matrix[i][next] - inst.distance_matrix[prev][next];
                        
                        if (consider_profit) {
                            cost -= inst.profits[i];
                        }

                        // Aktualizacja najlepszego i drugiego najlepszego kosztu
                        if (cost < best_cost) {
                            second_best_cost = best_cost;
                            best_cost = cost;
                            best_pos = pos + 1;
                        } else if (cost < second_best_cost) {
                            second_best_cost = cost;
                        }
                    }

                    if (cycle.size() == 2) {
                        second_best_cost = best_cost;
                    }

                    double regret = second_best_cost - best_cost;
                    
                    double score = weight_regret * regret - weight_cost * best_cost;

                    if (score > max_score) {
                        max_score = score;
                        best_node = i;
                        best_insert_pos = best_pos;
                    }
                }
            }
            cycle.insert(cycle.begin() + best_insert_pos, best_node);
            visited[best_node] = true;
        }
        return cycle;
    }

    // 4. Regret Heuristics (2-żal)
    std::vector<int> regretHeuristicPhaseOne(const Instance& inst, int start_node, bool consider_profit) {
        // Zwykły żal: waga żalu = 1.0, waga kosztu = 0.0
        return weightedRegretHeuristicPhaseOne(inst, start_node, consider_profit, 1.0, 0.0);
    }

    // 5. Ważony 2-żal
    std::vector<int> weightedRegretHeuristicPhaseOne(const Instance& inst, int start_node, bool consider_profit) {
        // Ważony żal: waga żalu = 1.0, waga kosztu = 1.0 
        return weightedRegretHeuristicPhaseOne(inst, start_node, consider_profit, 1.0, 1.0);
    }
};

#endif