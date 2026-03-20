#ifndef INSTANCE_HPP
#define INSTANCE_HPP

#include <vector>
#include <string>
#include <cmath>
#include <fstream>
#include <stdexcept>
#include <iostream>
#include <sstream>

struct Instance {
    std::vector<std::vector<int>> distance_matrix;
    std::vector<int> profits;
    int size;

    Instance(const std::string& filename) {
        std::ifstream file(filename);
        if (!file.is_open()) {
            throw std::runtime_error("Nie mozna otworzyc pliku: " + filename);
        }

        std::vector<std::pair<int, int>> coords;
        std::string line;
        
        while (std::getline(file, line)) {
            if (line.empty()) continue;

            std::stringstream ss(line);
            std::string cell;
            int x, y, profit;

            if (std::getline(ss, cell, ';') || std::getline(ss, cell, ',')) x = std::stoi(cell);
            if (std::getline(ss, cell, ';') || std::getline(ss, cell, ',')) y = std::stoi(cell);
            if (std::getline(ss, cell, ';') || std::getline(ss, cell, ',')) profit = std::stoi(cell);

            coords.push_back({x, y});
            profits.push_back(profit);
        }
        
        size = coords.size();
        distance_matrix.assign(size, std::vector<int>(size, 0));

        for (int i = 0; i < size; ++i) {
            for (int j = 0; j < size; ++j) {
                if (i != j) {
                    double dist = std::sqrt(std::pow(coords[i].first - coords[j].first, 2) + 
                                            std::pow(coords[i].second - coords[j].second, 2));
                    distance_matrix[i][j] = static_cast<int>(std::round(dist));
                }
            }
        }
    }
};

#endif