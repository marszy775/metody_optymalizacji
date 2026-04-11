#ifndef LOCALSEARCH_HPP
#define LOCALSEARCH_HPP

#include "solution.hpp"
#include "instance.hpp"
#include <vector>
#include <algorithm>
#include <random>
#include <chrono>

enum class MoveType { ADD_NODE, REMOVE_NODE, SWAP_NODES, SWAP_EDGES };

struct Move {
    MoveType type;
    int node1; 
    int node2; 
    int delta;

    Move(MoveType t, int n1, int n2, int d) : type(t), node1(n1), node2(n2), delta(d) {}
};

class LocalSearch {
public:
    static int deltaSwapNodes(const Instance& inst, const Solution& sol, int pos1, int pos2) {
        if (pos1 == pos2) return 0;
        int n = sol.path.size();
        if (pos1 > pos2) std::swap(pos1, pos2);

        int prev1 = sol.path[(pos1 - 1 + n) % n];
        int curr1 = sol.path[pos1];
        int next1 = sol.path[(pos1 + 1) % n];

        int prev2 = sol.path[(pos2 - 1 + n) % n];
        int curr2 = sol.path[pos2];
        int next2 = sol.path[(pos2 + 1) % n];

        int delta_dist = 0;

        if (pos1 + 1 == pos2) {
            delta_dist = inst.distance_matrix[prev1][curr2] + inst.distance_matrix[curr2][curr1] + inst.distance_matrix[curr1][next2] 
                         - inst.distance_matrix[prev1][curr1] - inst.distance_matrix[curr1][curr2] - inst.distance_matrix[curr2][next2];
        } 
        else if (pos1 == 0 && pos2 == n - 1) {
            delta_dist = inst.distance_matrix[prev2][curr1] + inst.distance_matrix[curr1][curr2] + inst.distance_matrix[curr2][next1] 
                         - inst.distance_matrix[prev2][curr2] - inst.distance_matrix[curr2][curr1] - inst.distance_matrix[curr1][next1];
        } 
        else {
            delta_dist = inst.distance_matrix[prev1][curr2] + inst.distance_matrix[curr2][next1] +
                         inst.distance_matrix[prev2][curr1] + inst.distance_matrix[curr1][next2] 
                         - inst.distance_matrix[prev1][curr1] - inst.distance_matrix[curr1][next1]
                         - inst.distance_matrix[prev2][curr2] - inst.distance_matrix[curr2][next2];
        }
        return -delta_dist; 
    }

    static int deltaSwapEdges(const Instance& inst, const Solution& sol, int pos1, int pos2) {
        if (pos1 == pos2) return 0;
        int n = sol.path.size();
        if (pos1 > pos2) std::swap(pos1, pos2);
        
        if (pos1 == 0 && pos2 == n - 1) return 0;

        int prev1 = sol.path[(pos1 - 1 + n) % n];
        int curr1 = sol.path[pos1];
        int curr2 = sol.path[pos2];
        int next2 = sol.path[(pos2 + 1) % n];

        int delta_dist = inst.distance_matrix[prev1][curr2] + inst.distance_matrix[curr1][next2]
                       - inst.distance_matrix[prev1][curr1] - inst.distance_matrix[curr2][next2];

        return -delta_dist;
    }

    static int deltaAddNode(const Instance& inst, const Solution& sol, int v_out, int pos) {
        int n = sol.path.size();
        if (n == 0) return sol.consider_profit ? inst.profits[v_out] : 0;
        
        int prev = sol.path[(pos - 1 + n) % n];
        int curr = sol.path[pos];

        int delta_dist = inst.distance_matrix[prev][v_out] + inst.distance_matrix[v_out][curr] - inst.distance_matrix[prev][curr];
        int profit = sol.consider_profit ? inst.profits[v_out] : 0;
        return profit - delta_dist;
    }

    static int deltaRemoveNode(const Instance& inst, const Solution& sol, int pos) {
        int n = sol.path.size();
        if (n <= 1) return -999999; 
        
        int prev = sol.path[(pos - 1 + n) % n];
        int curr = sol.path[pos];
        int next = sol.path[(pos + 1) % n];

        int delta_dist = inst.distance_matrix[prev][next] - inst.distance_matrix[prev][curr] - inst.distance_matrix[curr][next];
        int profit = sol.consider_profit ? inst.profits[curr] : 0;
        return -profit - delta_dist; 
    }

    static std::vector<Move> generateNeighborhood(const Instance& inst, const Solution& sol, int neighborhood_type) {
        std::vector<Move> moves;
        int n = sol.path.size();

        // 1. Ruchy zmiany wierzchołków
        for (int v_out = 0; v_out < inst.size; ++v_out) {
            if (!sol.is_in_path[v_out]) {
                int limit = (n == 0) ? 1 : n;
                for (int pos = 0; pos < limit; ++pos) {
                    moves.emplace_back(MoveType::ADD_NODE, v_out, pos, deltaAddNode(inst, sol, v_out, pos));
                }
            }
        }
        
        for (int pos = 0; pos < n; ++pos) {
            moves.emplace_back(MoveType::REMOVE_NODE, pos, -1, deltaRemoveNode(inst, sol, pos));
        }

        // 2. Ruchy wewnątrztrasowe (Tylko dla n >= 4. Dla n <= 3 zamiany nie zmieniają cyklu i powodują błędy!)
        if (n >= 4) {
            for (int i = 0; i < n - 1; ++i) {
                for (int j = i + 1; j < n; ++j) {
                    if (neighborhood_type == 1) { 
                        moves.emplace_back(MoveType::SWAP_NODES, i, j, deltaSwapNodes(inst, sol, i, j));
                    } else if (neighborhood_type == 2) { 
                        if (i == 0 && j == n - 1) continue; 
                        moves.emplace_back(MoveType::SWAP_EDGES, i, j, deltaSwapEdges(inst, sol, i, j));
                    }
                }
            }
        }
        return moves;
    }

    static void applyMove(Solution& sol, const Move& move) {
        sol.objective_value += move.delta;

        if (move.type == MoveType::ADD_NODE) {
            sol.path.insert(sol.path.begin() + move.node2, move.node1);
            sol.is_in_path[move.node1] = true;
        } 
        else if (move.type == MoveType::REMOVE_NODE) {
            int v = sol.path[move.node1];
            sol.path.erase(sol.path.begin() + move.node1);
            sol.is_in_path[v] = false;
        } 
        else if (move.type == MoveType::SWAP_NODES) {
            std::swap(sol.path[move.node1], sol.path[move.node2]);
        } 
        else if (move.type == MoveType::SWAP_EDGES) {
            std::reverse(sol.path.begin() + move.node1, sol.path.begin() + move.node2 + 1);
        }
    }

    static Solution steepest(Solution sol, const Instance& inst, int neighborhood_type) {
        bool improvement = true;
        while (improvement) {
            improvement = false;
            std::vector<Move> moves = generateNeighborhood(inst, sol, neighborhood_type);
            
            Move best_move(MoveType::ADD_NODE, -1, -1, 0); 
            
            for (const auto& m : moves) {
                if (m.delta > best_move.delta) {
                    best_move = m;
                    improvement = true;
                }
            }

            if (improvement) applyMove(sol, best_move);
        }
        return sol;
    }

    static Solution greedy(Solution sol, const Instance& inst, int neighborhood_type, std::mt19937& rng) {
        bool improvement = true;
        while (improvement) {
            improvement = false;
            std::vector<Move> moves = generateNeighborhood(inst, sol, neighborhood_type);
            
            std::shuffle(moves.begin(), moves.end(), rng);
            
            for (const auto& m : moves) {
                if (m.delta > 0) { 
                    applyMove(sol, m);
                    improvement = true;
                    break; 
                }
            }
        }
        return sol;
    }

    static Solution randomWalk(Solution sol, const Instance& inst, int neighborhood_type, std::mt19937& rng, double time_limit_ms) {
        auto start_time = std::chrono::high_resolution_clock::now();
        Solution best_sol = sol;

        if (time_limit_ms < 1.0) time_limit_ms = 1.0; 

        while (true) {
            auto current_time = std::chrono::high_resolution_clock::now();
            double elapsed_ms = std::chrono::duration<double, std::milli>(current_time - start_time).count();
            if (elapsed_ms >= time_limit_ms) break;

            std::vector<Move> moves = generateNeighborhood(inst, sol, neighborhood_type);
            if(moves.empty()) break;

            std::uniform_int_distribution<int> dist(0, moves.size() - 1);
            const Move& random_move = moves[dist(rng)];
            
            applyMove(sol, random_move);

            if (sol.objective_value > best_sol.objective_value) {
                best_sol = sol;
            }
        }
        return best_sol;
    }
};

#endif