#ifndef SOLUTION_HPP
#define SOLUTION_HPP

#include "instance.hpp"
#include <vector>

struct Solution {
    std::vector<int> path;
    std::vector<bool> is_in_path;
    int objective_value;
    bool consider_profit;

    // Pusty konstruktor
    Solution() : objective_value(0), consider_profit(true) {}

    // Konstruktor inicjalizujący na podstawie wygenerowanego cyklu
    Solution(const std::vector<int>& initial_path, const Instance& inst, bool calc_profit = true) {
        path = initial_path;
        consider_profit = calc_profit;
        is_in_path.assign(inst.size, false);
        for(int v : path) {
            is_in_path[v] = true;
        }
        objective_value = calculateObjective(inst, path, consider_profit);
    }

    // Funkcja licząca objective (zysk - dystans lub sam -dystans)
    static int calculateObjective(const Instance& inst, const std::vector<int>& cycle, bool consider_profit) {
        if (cycle.empty()) return 0;
        int total_dist = 0;
        int total_profit = 0;
        
        for (size_t i = 0; i < cycle.size(); ++i) {
            int current = cycle[i];
            int next = cycle[(i + 1) % cycle.size()];
            total_dist += inst.distance_matrix[current][next];
            if (consider_profit) {
                total_profit += inst.profits[current];
            }
        }
        
        // Zwracamy wartość, którą zawsze chcemy MAKSYMALIZOWAĆ
        if (consider_profit) {
            return total_profit - total_dist;
        } else {
            return -total_dist; 
        }
    }
};

#endif