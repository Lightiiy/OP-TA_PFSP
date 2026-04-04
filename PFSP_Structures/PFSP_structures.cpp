//
// Created by pherb on 19/03/2026.
//
#include "PFSP_Structures.h"
#include <algorithm>
#include <string>
#include <iostream>
#include <fstream>
#include <random>

void Individual::calculateFitness(const ProblemInstance& instance) {
    //MODIFIED from instance.numJobs to this->jobs.size()
    //When using instance solvers which expand the best found solution per permutation
    int totalJobs = (int)this->jobs.size();
    int totalMachines = instance.numMachines;

    std::vector<std::vector<long long>>  completionTimeTable(totalJobs, std::vector<long long>(totalMachines, 0));

    for (int jobIndex = 0; jobIndex < totalJobs; ++jobIndex) {
        int currentJobId = this->jobs[jobIndex];

        for (int machineIndex = 0; machineIndex < totalMachines; machineIndex++) {
            int currentProcessingTime = instance.processingTimes[machineIndex][currentJobId];

            if (jobIndex ==0 && machineIndex == 0) {
                completionTimeTable[jobIndex][machineIndex] = currentProcessingTime;
            }
            else if ( jobIndex == 0) {
                long long timeOnPreviousMachine = completionTimeTable[jobIndex][machineIndex -1 ];
                completionTimeTable[jobIndex][machineIndex] = timeOnPreviousMachine + currentProcessingTime;
            }
            else if (machineIndex == 0) {
                long long timePreviousJobFinished = completionTimeTable[jobIndex - 1][machineIndex];
                completionTimeTable[jobIndex][machineIndex] = timePreviousJobFinished + currentProcessingTime;
            }
            else {
                long long timeOnPreviousMachine = completionTimeTable[jobIndex][machineIndex - 1];
                long long timePreviousJobFinished = completionTimeTable[jobIndex - 1][machineIndex];

                completionTimeTable[jobIndex][machineIndex] = std::max(timeOnPreviousMachine, timePreviousJobFinished) + currentProcessingTime;
            }
        }
    }

    long long totalFlowTime = 0;
    int lastMachineIndex = totalMachines -1;

    for (int jobIndex =0; jobIndex < totalJobs; ++jobIndex) {
        totalFlowTime += completionTimeTable[jobIndex][lastMachineIndex];
    }
    this->fitness = totalFlowTime;
}

void Individual::generateRandom(int numJobs) {
    this->jobs.resize(numJobs);

    std::iota(this->jobs.begin(), this->jobs.end(), 0);

    static std::random_device rd;
    static std::mt19937 generator(rd());

    std::shuffle(this->jobs.begin(), this->jobs.end(), generator);
    this->fitness = 0;
}

bool ProblemInstance::loadFromFile(const std::string& filename) {
    std::ifstream file(filename);

    if (!file.is_open()) {
        std::cerr << "Error opening file " << filename << std::endl;
        return false;
    }

    if (!(file >> numJobs >> numMachines)) {
        std::cerr << "Error reading from file " << filename << std::endl;
        return false;
    }

    processingTimes.assign(numMachines, std::vector<int>(numJobs));

    for (int machineIndex = 0; machineIndex < numMachines; ++machineIndex) {
        for (int jobIndex = 0; jobIndex < numJobs; ++jobIndex) {
            if (!(file >> processingTimes[machineIndex][jobIndex])) {

            std::cerr << "Error: Unexpected end of file while reading processing times."<< std::endl;
            return false;
            }
        }
    }

    file.close();
    return true;
}

void ProblemInstance::generateRandom(int jobs, int machines, int minTime, int maxTime) {
    this->numJobs = jobs;
    this->numMachines = machines;

    std::random_device rd;
    std::mt19937 generator(rd());
    std::uniform_int_distribution<int> distribution(minTime, maxTime);

    processingTimes.assign(numMachines, std::vector<int>(numJobs));

    for (int i = 0; i < numMachines; ++i) {
        for (int j = 0; j < numJobs; ++j) {
            processingTimes[i][j] = distribution(generator);
        }
    }
}

Individual Solver::runGreedy(const ProblemInstance &instance) {
    std::vector<int> jobPool(instance.numJobs);
    std::iota(jobPool.begin(), jobPool.end(), 0);

    std::vector<int> bestSequence;

    for (int nextJobId : jobPool) {
        long long bestFitnessFound = -1;
        int bestInsertIndex = 0;

        for (int i =0; i<=bestSequence.size(); ++i) {
            std::vector<int> testSequence = bestSequence;
            testSequence.insert(testSequence.begin() + i, nextJobId);

            Individual tempIndividual;
            tempIndividual.jobs = testSequence;
            tempIndividual.calculateFitness(instance);

            if (bestFitnessFound == -1 || tempIndividual.fitness < bestFitnessFound) {
                bestFitnessFound = tempIndividual.fitness;
                bestInsertIndex = i;
            }
        }

        bestSequence.insert(bestSequence.begin() + bestInsertIndex, nextJobId);
    }

    Individual finalResult;
    finalResult.jobs = bestSequence;
    finalResult.calculateFitness(instance);
    return finalResult;
}

Individual Solver::runRandomSearch(const ProblemInstance &instance, int iterations) {
    Individual bestOverall;
    bestOverall.fitness = -1;

    for (int i=0; i < iterations; ++i) {
        Individual tempIndividual;
        tempIndividual.generateRandom(instance.numJobs);
        tempIndividual.calculateFitness(instance);
        printf("Found bestOverall: %d and tempIndividual: %d\n",bestOverall.fitness, tempIndividual.fitness);

        if (bestOverall.fitness == -1 || tempIndividual.fitness < bestOverall.fitness) {
            bestOverall = tempIndividual;
        }
    }
    return bestOverall;
}

