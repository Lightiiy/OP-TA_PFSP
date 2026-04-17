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


struct VectorHash {
    size_t operator()(const std::vector<int>& v) const;
};

class Solver {
    public:
    long long evaluationLimit;
    long long currentEvaluation;

    static Individual runGreedy (const ProblemInstance& instance);
    static Individual runRandomSearch (const ProblemInstance& instance, int iterations);
    static Individual runGeneticSearch (const ProblemInstance& instance, int popSize, int generations);
    static Individual runTabuSearch (const ProblemInstance& instance ,int maxIterations, Individual startPoint = Individual());

private:
    static Individual selectParent(const std::vector<Individual>& population, int tournamentSize);
    static Individual orderCrossover(const Individual& parent1, const Individual& parent2, int numJobs);
    static void mutation(Individual& child);
};

struct RunStats {
    int best;
    int worst;
    double average;
    double stdDev;
    double rpd;
    double avgTime;
};

class Analyzer {
    public:
    static RunStats calculateMetrics(const std::vector<int>& results, const std::vector<double>& times, int bkv);
    static void printReportRow(const std::string& instanceName, const RunStats& stats);
    static void logRunToCSV(const std::string& filename, const std::string& instance,
                           const std::string& algo, int runIdx, int fitness, double time, int bkv);
};

#endif //PROJECTS_PFSP_STRUCTURES_H