#include <iostream>
#include <limits>
#include <chrono>
#include <map>

#include "PFSP_Structures/PFSP_Structures.h"

int main() {

    std::vector<std::pair<std:: string, int>> testCases = {
        {"tai20_5_0", 14033},
        {"tai20_10_0", 20911},
        {"tai20_20_0", 33623},
        {"tai100_10_0", 300566},
        {"tai100_20_0", 367267},
        {"tai500_20_0", 6687476}
    };

    long long minBudget = 100000;
    long long maxBudget = 5000000;
    long long budgetStep = (maxBudget - minBudget) / (testCases.size() - 1);


    for (int fileIndex = 0; fileIndex < testCases.size(); ++fileIndex) {
        std::string fileName = testCases[fileIndex].first;
        int bkv = testCases[fileIndex].second;

        ProblemInstance instance;
        if (!instance.loadFromFile( "Data/" + fileName + ".fsp")) continue;

        long long currentBudget = minBudget + (fileIndex * budgetStep);
        int minPop = 40;
        int maxPop = 200;
        int popStep = (maxPop - minPop) / (testCases.size() - 1);
        int currentPop = minPop + (fileIndex * popStep);

        //# testing Greedy once
        auto startGreedy = std::chrono::high_resolution_clock::now();
        Individual greedySearch = Solver::runGreedy(instance);
        auto endGreedy = std::chrono::high_resolution_clock::now();

        Analyzer::logRunToCSV("experiment_results.csv", fileName, "GreedySearch", 0, (int)greedySearch.fitness, (endGreedy - startGreedy).count(), bkv);


        double greedyTime = std::chrono::duration<double>(endGreedy - startGreedy).count();
        RunStats gStats = Analyzer::calculateMetrics({(int)greedySearch.fitness}, {greedyTime}, bkv);
        Analyzer::printReportRow(fileName + " [Greedy]", gStats);

        //# testing Random 10 times
        std::vector<int> randomFit; std::vector<double> randomTime;
        for (int run = 0; run < 10; ++run) {
            auto startRandom = std::chrono::high_resolution_clock::now();
            Individual randomSearch = Solver::runRandomSearch(instance, (int)currentBudget);
            auto endRandom = std::chrono::high_resolution_clock::now();

            Analyzer::logRunToCSV("experiment_results.csv", fileName, "RandomSearch", run, (int)randomSearch.fitness, (endRandom - startRandom).count(), bkv);

            randomFit.push_back((int)randomSearch.fitness);
            randomTime.push_back(std::chrono::duration<double>(endRandom - startRandom).count());
        }
        Analyzer::printReportRow(fileName + " [Random]", Analyzer::calculateMetrics(randomFit, randomTime, bkv));

        //# testing Genetic 10 times
        std::vector<int> geneticFit; std::vector<double> geneticTime;
        int generations = (int)(currentBudget / currentPop);
        for (int run = 0; run < 10; ++run) {
            auto startGenetic = std::chrono::high_resolution_clock::now();
            Individual geneticSearch = Solver::runGeneticSearch(instance, currentPop, generations);
            auto geneticEnd = std::chrono::high_resolution_clock::now();

            Analyzer::logRunToCSV("experiment_results.csv", fileName, "GeneticSearch", run, (int)geneticSearch.fitness, (geneticEnd - startGenetic).count(), bkv);

            geneticFit.push_back((int)geneticSearch.fitness);
            geneticTime.push_back(std::chrono::duration<double>(geneticEnd - startGenetic).count());
        }
        Analyzer::printReportRow(fileName + " [GA]", Analyzer::calculateMetrics(geneticFit, geneticTime, bkv));

        // 4. testing tabu 10 times
        std::vector<int> tabuFit; std::vector<double> tabuTime;
        int neighborhoodSize = (instance.numJobs * (instance.numJobs - 1)) / 2;
        int maxTabuIterations = (int)(currentBudget / neighborhoodSize);
        if (maxTabuIterations < 1) maxTabuIterations = 1;

        for (int run = 0; run < 10; ++run) {
            Individual startPoint;
            if (run == 0) startPoint = greedySearch; // Use pre-calculated greedy
            else startPoint.generateRandom(instance.numJobs);

            auto startTabu = std::chrono::high_resolution_clock::now();
            Individual tabuSearch = Solver::runTabuSearch(instance, maxTabuIterations, startPoint);
            auto endTabu = std::chrono::high_resolution_clock::now();

            Analyzer::logRunToCSV("experiment_results.csv", fileName, "TabuSearch", run, (int)tabuSearch.fitness, (endTabu - startTabu).count(), bkv);

            tabuFit.push_back((int)tabuSearch.fitness);
            tabuTime.push_back(std::chrono::duration<double>(endTabu - startTabu).count());
        }
        Analyzer::printReportRow(fileName + " [Tabu]", Analyzer::calculateMetrics(tabuFit, tabuTime, bkv));
        std::cout << std::string(80, '-') << std::endl;
    }


return 0;
}
//## testing of methods
// instance.loadFromFile("Data/tai500_20_0.fsp");
// // instance.generateRandom(500, 20);
// // std::cout<<"generated the random problem, proceeding with Genetic Search: \n";
// Individual greedySearchResult = Solver::runGreedy(instance);
// // printf("GreedySearchResult: %ld\n", greedySearchResult.fitness);
// Individual randomSearchResult = Solver::runRandomSearch(instance, instance.numJobs * instance.numJobs);
// // printf("RandomSearchResult: %ld\n", randomSearchResult.fitness);
// Individual geneticSearchResult = Solver::runGeneticSearch(instance,500, 1000);
// // printf("GeneticSearchResult: %ld\n", geneticSearchResult.fitness);
// Individual tabuSearchResult =  Solver::runTabuSearch(instance, 1000);
// // printf("TabuSearchResult: %ld\n", tabuSearchResult.fitness);
//
// printf("greedySearchResult: %ld , randomSearchResult: %ld, geneticSearchResult: %ld, tabuSearchResult: %ld", greedySearchResult.fitness, randomSearchResult.fitness, geneticSearchResult.fitness, tabuSearchResult.fitness);
//