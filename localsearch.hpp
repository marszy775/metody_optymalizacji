#ifndef LOCALSEARCH_HPP
#define LOCALSEARCH_HPP

#include "solution.hpp"
#include "instance.hpp"

enum class MoveType {
    ADD_NODE,
    REMOVE_NODE,
    SWAP_NODES,
    SWAP_EDGES
};

struct Move {
    MoveType type;
    int node1; // Indeks w wektorze path lub wierzchołek spoza trasy
    int node2; // Indeks w wektorze path
    int delta;

    Move(MoveType t, int n1, int n2, int d) : type(t), node1(n1), node2(n2), delta(d) {}
};

class LocalSearch {
public:
    // --- FUNKCJE LICZĄCE DELTĘ --- //

    // Delta dla wymiany węzłów (v_i z v_j wewnątrz trasy)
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

        // Jeśli sąsiadują ze sobą
        if (pos1 + 1 == pos2) {
            delta_dist = inst.distance_matrix[prev1][curr2] + 
                         inst.distance_matrix[curr2][curr1] + 
                         inst.distance_matrix[curr1][next2] 
                         - inst.distance_matrix[prev1][curr1] 
                         - inst.distance_matrix[curr1][curr2] 
                         - inst.distance_matrix[curr2][next2];
        } 
        // Przypadek brzegowy: sąsiadują przez koniec i początek wektora
        else if (pos1 == 0 && pos2 == n - 1) {
            delta_dist = inst.distance_matrix[prev2][curr1] + 
                         inst.distance_matrix[curr1][curr2] + 
                         inst.distance_matrix[curr2][next1] 
                         - inst.distance_matrix[prev2][curr2] 
                         - inst.distance_matrix[curr2][curr1] 
                         - inst.distance_matrix[curr1][next1];
        } 
        // Brak sąsiedztwa
        else {
            delta_dist = inst.distance_matrix[prev1][curr2] + inst.distance_matrix[curr2][next1] +
                         inst.distance_matrix[prev2][curr1] + inst.distance_matrix[curr1][next2] 
                         - inst.distance_matrix[prev1][curr1] - inst.distance_matrix[curr1][next1]
                         - inst.distance_matrix[prev2][curr2] - inst.distance_matrix[curr2][next2];
        }

        // Przy wymianie węzłów profit się nie zmienia
        return -delta_dist; 
    }

    // Delta dla wymiany krawędzi (2-opt, odwrócenie podciągu od pos1 do pos2 włącznie)
    static int deltaSwapEdges(const Instance& inst, const Solution& sol, int pos1, int pos2) {
        if (pos1 == pos2) return 0;
        int n = sol.path.size();
        if (pos1 > pos2) std::swap(pos1, pos2);

        int prev1 = sol.path[(pos1 - 1 + n) % n];
        int curr1 = sol.path[pos1];
        int curr2 = sol.path[pos2];
        int next2 = sol.path[(pos2 + 1) % n];

        int delta_dist = inst.distance_matrix[prev1][curr2] + inst.distance_matrix[curr1][next2]
                       - inst.distance_matrix[prev1][curr1] - inst.distance_matrix[curr2][next2];

        return -delta_dist;
    }

    // Dodanie węzła 'v_out' na pozycję 'pos' (pomiędzy pos-1 a pos)
    static int deltaAddNode(const Instance& inst, const Solution& sol, int v_out, int pos) {
        int n = sol.path.size();
        int prev = sol.path[(pos - 1 + n) % n];
        int curr = sol.path[pos];

        int delta_dist = inst.distance_matrix[prev][v_out] + inst.distance_matrix[v_out][curr] 
                       - inst.distance_matrix[prev][curr];
        
        int profit = sol.consider_profit ? inst.profits[v_out] : 0;
        return profit - delta_dist;
    }

    // Usunięcie węzła z pozycji 'pos'
    static int deltaRemoveNode(const Instance& inst, const Solution& sol, int pos) {
        int n = sol.path.size();
        int prev = sol.path[(pos - 1 + n) % n];
        int curr = sol.path[pos];
        int next = sol.path[(pos + 1) % n];

        int delta_dist = inst.distance_matrix[prev][next] 
                       - inst.distance_matrix[prev][curr] - inst.distance_matrix[curr][next];
        
        int profit = sol.consider_profit ? inst.profits[curr] : 0;
        return -profit - delta_dist; 
    }
};

#endif