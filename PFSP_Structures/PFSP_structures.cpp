//
// Created by pherb on 19/03/2026.
//
#include "PFSP_Structures.h"
#include <algorithm>
#include <filesystem>
#include <string>
#include <iostream>
#include <fstream>
#include <random>
#include <set>
#include <unordered_map>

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
    if (!file.is_open()) return false;

    std::string line;
    bool dimensionsFound = false;

    while (std::getline(file, line)) {
        if (line.find("number of jobs") != std::string::npos) {
            if (std::getline(file, line)) {
                std::stringstream ss(line);
                long long seed, ub, lb;
                if (ss >> this->numJobs >> this->numMachines >> seed >> ub >> lb) {
                    dimensionsFound = true;
                    break;
                }
            }
        }
    }

    if (!dimensionsFound) return false;

    this->processingTimes.assign(numMachines, std::vector<int>(numJobs));

    while (std::getline(file, line)) {
        if (line.find("processing times") != std::string::npos) {
            for (int m = 0; m < numMachines; ++m) {
                for (int j = 0; j < numJobs; ++j) {
                    if (!(file >> this->processingTimes[m][j])) {
                        return false;
                    }
                }
            }
            return true;
        }
    }
    return false;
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
        if (bestOverall.fitness == -1 || tempIndividual.fitness < bestOverall.fitness) {
            bestOverall = tempIndividual;
        }
    }
    return bestOverall;
}

Individual Solver::runGeneticSearch(const ProblemInstance &instance, int popSize, int generations) {
    std::vector<Individual> population(popSize);

    population[0] = runGreedy(instance);

    for (int i = 1; i < popSize; ++i) {
        population[i].generateRandom(instance.numJobs);
        population[i].calculateFitness(instance);
    }

    int stagnantGens = 0;
    long long bestEverFitnessFound = population[0].fitness;

    for (int i = 0; i < generations; ++i) {
        int bestIdx = 0;
        //explain the use of unorderedMap and why we need VectorHash for GenCache
        std::unordered_map<std::vector<int>, long long, VectorHash> currentGenCache;

        for (const Individual& ind : population) {
            currentGenCache[ind.jobs] = ind.fitness;
        }

        for (int j = 1; j < popSize; ++j) {
            if (population[j].fitness < population[bestIdx].fitness) {
                bestIdx = j;
            }
        }

        if (population[bestIdx].fitness < bestEverFitnessFound) {
            bestEverFitnessFound = population[bestIdx].fitness;
            stagnantGens = 0;
        }
        else {
            stagnantGens++;
        }

        std::vector<Individual> nextGeneration;
        nextGeneration.push_back(population[bestIdx]);

        float mutationRate = (stagnantGens > popSize) ? (0.1f + (0.01f * stagnantGens)) : 0.1f;

        while (nextGeneration.size() < popSize) {
            Individual parent1 = selectParent(population, 5);
            Individual parent2 = selectParent(population, 5);

            Individual child = orderCrossover(parent1, parent2, instance.numJobs);
            float roll = static_cast<float>(rand()) / RAND_MAX;
            if (roll < mutationRate) {
                mutation(child);
            }
            //explain this line
            std::unordered_map<std::vector<int>, long long, VectorHash>::iterator it = currentGenCache.find(child.jobs) ;

            if (it != currentGenCache.end()) {
                //the hell is second
                child.fitness = it->second;

            }
            else {
                child.calculateFitness(instance);
                //add a unique child to the cache in case an exact copy has appeared among the children
                currentGenCache[child.jobs] = child.fitness;
            }

            nextGeneration.push_back(child);
        }
        population = nextGeneration;
    }
    std::sort(population.begin(), population.end(), [](const Individual& a, const Individual& b) {
        return a.fitness < b.fitness;
    });

    return population[0];
}

Individual Solver::selectParent(const std::vector<Individual> &population, int tournamentSize) {
    int bestIdx = rand() % population.size();

    for (int i = 1; i< tournamentSize; ++i) {
        int nextIdx = rand() % population.size();
        if (population[nextIdx].fitness < population[bestIdx].fitness) {
            bestIdx = nextIdx;
        }
    }

    return population[bestIdx];
}

Individual Solver::orderCrossover(const Individual &parent1, const Individual &parent2, int numJobs) {
    Individual child;
    child.jobs.assign(numJobs, -1);
    std::vector<bool> isInChild(numJobs, false);

    int cut1 = rand() % numJobs;
    int cut2 = rand() % numJobs;
    if (cut1 > cut2) std::swap(cut1, cut2);

    for (int i= cut1; i<=cut2; ++i) {
        child.jobs[i] = parent1.jobs[i];
        isInChild[parent1.jobs[i]] = true;
    }

    int childIdx = (cut2 + 1) % numJobs;
    int parentIdx = (cut2 + 1) % numJobs;
    int jobsAdded = (cut2 - cut1) + 1;


    while (jobsAdded < numJobs) {
        int jobsFromParent2 = parent2.jobs[parentIdx];
        if (!isInChild[jobsFromParent2]) {
            child.jobs[childIdx] = jobsFromParent2;
            childIdx = (childIdx + 1) % numJobs;
            jobsAdded++;
        }
        parentIdx = (parentIdx + 1) % numJobs;
    }
    return child;
}

void Solver::mutation(Individual &child) {
    int numJobs = child.jobs.size();
    if (numJobs < 2) return;

    int from = rand() % numJobs;
    int to;

    do {
        to = rand() % numJobs;
    } while (to == from);

    if (from < to) {
        std::rotate(child.jobs.begin() + from,
                    child.jobs.begin() + from + 1,
                    child.jobs.begin() + to + 1);
    } else {
        std::rotate(child.jobs.begin() + to,
                    child.jobs.begin() + from,
                    child.jobs.begin() + from + 1);
    }

    //## mutation by swap. decided for a more drastic mutation method

        // int idx1 = rand() % child.jobs.size();
        // int idx2 = rand() % child.jobs.size();
        //
        // if (idx1 != idx2) {
        //     std::swap(child.jobs[idx1], child.jobs[idx2]);
        // }

}
//explain this VectorHash
size_t VectorHash::operator()(const std::vector<int>& v) const {
    size_t seed = 0;
    for (int jobID : v) {
        seed ^= static_cast<size_t>(jobID) + 0x9e3779b9U + (seed << 6) + (seed >> 2);
    }

    return seed;
}

Individual Solver::runTabuSearch(const ProblemInstance& instance, int maxIterations, Individual startPoint) {
    int n = instance.numJobs;
    int tenure = n /10;

    std::unordered_map<std::vector<int>, long long, VectorHash> localCache;

    std::vector<std::vector<int>> tabuMatrix(n,std::vector<int>(n,0));

    Individual current;
    if (startPoint.jobs.empty()) {
        current = runGreedy(instance);
    }
    else {
        current = startPoint;
    }

    current.calculateFitness(instance);
    localCache[current.jobs] = current.fitness;

    Individual bestEver = current;

    for ( int iteration = 0; iteration < maxIterations; ++iteration) {
        int bestI = -1, bestJ = -1;
        long long bestNeighbourFitness = -1;

        for (int i = 0; i < n - 1; ++i) {
            for (int j = i + 1; j < n; j++) {
                std::swap(current.jobs[i],current.jobs[j]);

                if (localCache.count(current.jobs)) {
                    current.fitness = localCache[current.jobs];
                }
                else {
                    current.calculateFitness(instance);
                    localCache[current.jobs] = current.fitness;
                }

                bool isTabu = tabuMatrix[i][j] > iteration;
                bool aspirationMet = current.fitness < bestEver.fitness;

                if (!isTabu || aspirationMet) {
                    if (bestNeighbourFitness == -1 || current.fitness < bestNeighbourFitness) {
                        bestNeighbourFitness = current.fitness;
                        bestI = i;
                        bestJ = j;
                    }
                }
                std::swap(current.jobs[i],current.jobs[j]);
            }
        }

        if (bestI != -1 && bestJ != -1) {
            std::swap(current.jobs[bestI],current.jobs[bestJ]);
            current.fitness = bestNeighbourFitness;

            tabuMatrix[bestI][bestJ] = iteration + tenure;
            tabuMatrix[bestJ][bestI] = iteration + tenure;

            if (current.fitness < bestEver.fitness) {
                bestEver = current;
            }
        } else {
            break;
        }

    }
    return bestEver;
}

RunStats Analyzer::calculateMetrics(const std::vector<int>& results, const std::vector<double>& times, int bestKnownValue) {
    RunStats stats;
    size_t numRuns = results.size();

    stats.best = *std::min_element(results.begin(), results.end());
    stats.worst = *std::max_element(results.begin(), results.end());

    double totalFitness = std::accumulate(results.begin(), results.end(), 0.0);
    stats.average = totalFitness / numRuns;

    double squaredDifferencesSum = 0;
    for (int fitness : results) {
        double diff = fitness - stats.average;
        squaredDifferencesSum += (diff * diff);
    }
    stats.stdDev = std::sqrt(squaredDifferencesSum / numRuns);

    // 2. RPD Calculation (Relative Percentage Deviation)
    stats.rpd = ((stats.average - bestKnownValue) / bestKnownValue) * 100.0;

    // 3. Time Calculations
    double totalTime = std::accumulate(times.begin(), times.end(), 0.0);
    stats.avgTime = totalTime / numRuns;

    return stats;
}

void Analyzer::printReportRow(const std::string& instanceName, const RunStats& stats) {
    // Formatting to match the professional look required by the task
    std::cout << std::left << std::setw(15) << instanceName
              << std::right << std::setw(10) << stats.best
              << std::setw(12) << (int)stats.average
              << std::setw(10) << std::fixed << std::setprecision(2) << stats.stdDev
              << std::setw(12) << std::setprecision(3) << stats.avgTime
              << std::setw(10) << std::setprecision(2) << stats.rpd << "%"
              << std::endl;
}

void Analyzer::logRunToCSV(const std::string& filename, const std::string& instance,
                           const std::string& algo, int runIdx, int fitness, double time, int bkv) {
    std::ofstream file;
    // Check if file exists to write header
    std::ifstream check(filename);
    bool exists = check.good();
    check.close();

    file.open(filename, std::ios::app);
    if (!exists) {
        file << "Instance,Algorithm,Run,Fitness,Time,RPD\n";
    }

    double rpd = ((double)(fitness - bkv) / bkv) * 100.0;
    file << instance << "," << algo << "," << runIdx << ","
         << fitness << "," << time << "," << rpd << "\n";
    file.close();
}