#ifndef LOCALSEARCH3_HPP
#define LOCALSEARCH3_HPP

#include "solution.hpp"
#include "instance.hpp"
#include <vector>
#include <algorithm>
#include <random>

enum class MoveType3 { ADD_NODE, REMOVE_NODE, SWAP_EDGES };

// Struktura ruchu oparta na ID wierzchołków
struct Move3 {
    MoveType3 type;
    int id1, id2, id3, id4; 
    int delta;

    Move3(MoveType3 t, int i1, int i2, int i3, int i4, int d) 
        : type(t), id1(i1), id2(i2), id3(i3), id4(i4), delta(d) {}

    bool operator<(const Move3& other) const {
        return delta > other.delta; 
    }
};

class LocalSearchTask3 {
private:
    static int getPos(const std::vector<int>& path, int node) {
        auto it = std::find(path.begin(), path.end(), node);
        if (it != path.end()) return std::distance(path.begin(), it);
        return -1;
    }

    // Sprawdzenie aplikowalności ruchu względem obecnego rozwiązania
    static bool isMoveApplicable(const Move3& m, const Solution& sol) {
        int n = sol.path.size();
        if (n == 0) return false;

        if (m.type == MoveType3::ADD_NODE) {
            if (sol.is_in_path[m.id1]) return false;
            int pos_prev = getPos(sol.path, m.id2);
            if (pos_prev == -1) return false;
            return sol.path[(pos_prev + 1) % n] == m.id3;
        } 
        else if (m.type == MoveType3::REMOVE_NODE) {
            int pos_curr = getPos(sol.path, m.id1);
            if (pos_curr == -1) return false;
            return sol.path[(pos_curr - 1 + n) % n] == m.id2 && sol.path[(pos_curr + 1) % n] == m.id3;
        } 
        else if (m.type == MoveType3::SWAP_EDGES) {
            int pos_u1 = getPos(sol.path, m.id1);
            int pos_u2 = getPos(sol.path, m.id3);
            if (pos_u1 == -1 || pos_u2 == -1) return false;
            return sol.path[(pos_u1 + 1) % n] == m.id2 && sol.path[(pos_u2 + 1) % n] == m.id4;
        }
        return false;
    }

    // Aplikacja ruchu
    static void applyMove3(Solution& sol, const Move3& move) {
        sol.objective_value += move.delta;
        int n = sol.path.size();

        if (move.type == MoveType3::ADD_NODE) {
            int pos_prev = getPos(sol.path, move.id2);
            sol.path.insert(sol.path.begin() + pos_prev + 1, move.id1);
            sol.is_in_path[move.id1] = true;
        } 
        else if (move.type == MoveType3::REMOVE_NODE) {
            int pos_curr = getPos(sol.path, move.id1);
            sol.path.erase(sol.path.begin() + pos_curr);
            sol.is_in_path[move.id1] = false;
        } 
        else if (move.type == MoveType3::SWAP_EDGES) {
            int pos_u1 = getPos(sol.path, move.id1);
            int pos_u2 = getPos(sol.path, move.id3);
            int start_rev = (pos_u1 + 1) % n;
            int end_rev = pos_u2;
            if (start_rev <= end_rev) {
                std::reverse(sol.path.begin() + start_rev, sol.path.begin() + end_rev + 1);
            } else {
                std::reverse(sol.path.begin() + end_rev + 1, sol.path.begin() + start_rev);
            }
        }
    }

    // Generator ruchów (z opcjonalnym filtrem krawędzi kandydackich)
    static std::vector<Move3> generateAllMoves(const Instance& inst, const Solution& sol, 
                                               const std::vector<std::vector<int>>* nearest_neighbors = nullptr) {
        std::vector<Move3> moves;
        int n = sol.path.size();

        for (int v_out = 0; v_out < inst.size; ++v_out) {
            if (!sol.is_in_path[v_out]) {
                for (int pos = 0; pos < n; ++pos) {
                    int prev = sol.path[pos], next = sol.path[(pos + 1) % n];
                    if (nearest_neighbors) {
                        const auto& nn = (*nearest_neighbors)[v_out];
                        if (std::find(nn.begin(), nn.end(), prev) == nn.end() && 
                            std::find(nn.begin(), nn.end(), next) == nn.end()) continue;
                    }
                    int delta = (sol.consider_profit ? inst.profits[v_out] : 0) - 
                                (inst.distance_matrix[prev][v_out] + inst.distance_matrix[v_out][next] - inst.distance_matrix[prev][next]);
                    if (delta > 0) moves.emplace_back(MoveType3::ADD_NODE, v_out, prev, next, -1, delta);
                }
            }
        }
        
        for (int pos = 0; pos < n; ++pos) {
            int prev = sol.path[(pos - 1 + n) % n], curr = sol.path[pos], next = sol.path[(pos + 1) % n];
            int delta = - (sol.consider_profit ? inst.profits[curr] : 0) - 
                        (inst.distance_matrix[prev][next] - inst.distance_matrix[prev][curr] - inst.distance_matrix[curr][next]);
            if (delta > 0) moves.emplace_back(MoveType3::REMOVE_NODE, curr, prev, next, -1, delta);
        }

        if (n >= 4) {
            for (int i = 0; i < n - 1; ++i) {
                for (int j = i + 2; j < n; ++j) {
                    if (i == 0 && j == n - 1) continue; 
                    int u1 = sol.path[i], v1 = sol.path[(i + 1) % n], u2 = sol.path[j], v2 = sol.path[(j + 1) % n];
                    if (nearest_neighbors) {
                        const auto& nn_u1 = (*nearest_neighbors)[u1];
                        if (std::find(nn_u1.begin(), nn_u1.end(), u2) == nn_u1.end()) continue;
                    }
                    int delta = -(inst.distance_matrix[u1][u2] + inst.distance_matrix[v1][v2] - 
                                  inst.distance_matrix[u1][v1] - inst.distance_matrix[u2][v2]);
                    if (delta > 0) moves.emplace_back(MoveType3::SWAP_EDGES, u1, v1, u2, v2, delta);
                }
            }
        }
        std::sort(moves.begin(), moves.end());
        return moves;
    }

public:
    // Wersja alternatywna algorytmu z Listą Ruchów (LM)
    static Solution steepestWithLM(Solution sol, const Instance& inst, const std::vector<std::vector<int>>* nn = nullptr) {
        std::vector<Move3> LM;
        bool global_improvement = true;
        
        while (global_improvement) {
            // Jeśli lista jest pusta, ocenia wszystkie nowe ruchy i buduje ją na nowo
            if (LM.empty()) {
                LM = generateAllMoves(inst, sol, nn);
                if (LM.empty()) {
                    global_improvement = false; // Całkowity brak ruchów poprawiających - KONIEC
                    break;
                }
            }

            bool move_applied = false;
            // Przeglądanie istniejącej listy
            for (auto it = LM.begin(); it != LM.end(); ) {
                if (isMoveApplicable(*it, sol)) {
                    applyMove3(sol, *it);
                    it = LM.erase(it);
                    move_applied = true;
                    break; // Wychodzimy z FOR, wracamy do początku listy LM (zgodnie z "steepest" bierzemy najwyższy z pozostałych)
                } else {
                    it = LM.erase(it); // Usuń ruch, który stał się nieaplikowalny
                }
            }
            // Jeśli FOR się skończył i nie zaaplikowano ruchu, lista LM jest teraz pusta.
        }
        return sol;
    }

    // Wyznaczenie ruchów kandydackich (k najbliższych sąsiadów)
    static std::vector<std::vector<int>> precomputeNearestNeighbors(const Instance& inst, int k = 10) {
        std::vector<std::vector<int>> nn(inst.size);
        for (int i = 0; i < inst.size; ++i) {
            std::vector<std::pair<int, int>> dists;
            for (int j = 0; j < inst.size; ++j) if (i != j) dists.push_back({inst.distance_matrix[i][j], j});
            std::sort(dists.begin(), dists.end());
            for (int j = 0; j < k && j < (int)dists.size(); ++j) nn[i].push_back(dists[j].second);
        }
        return nn;
    }

    // Standardowe wyszukiwanie z użyciem krawędzi kandydackich
    static Solution steepestCandidate(Solution sol, const Instance& inst, const std::vector<std::vector<int>>& nn) {
        while (true) {
            std::vector<Move3> moves = generateAllMoves(inst, sol, &nn);
            if (moves.empty()) break;
            applyMove3(sol, moves[0]);
        }
        return sol;
    }

    // połączenie LM + Ruchy Kandydackie
    static Solution steepestWithLMCandidate(Solution sol, const Instance& inst, const std::vector<std::vector<int>>& nn) {
        return steepestWithLM(sol, inst, &nn);
    }
};

#endif