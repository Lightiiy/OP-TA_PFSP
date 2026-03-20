//
// Created by pherb on 19/03/2026.
//

#ifndef PROJECTS_PFSP_STRUCTURES_H
#define PROJECTS_PFSP_STRUCTURES_H

#include <vector>
#include <string>

class ProblemInstance {
public:
    int numJobs;
    int numMachines;

    std::vector<std::vector<int>> processingTimes;

    bool loadFromFile(const std::string& filename);

    void generateRandom(int jobs, int machines, int minTime = 1, int maxTime = 99);
};

class Individual {
public:
    std::vector<int> jobs;
    long fitness;

    void calculateFitness(const ProblemInstance& instance);

    void generateRandom(int numJobs);
};

#endif //PROJECTS_PFSP_STRUCTURES_H