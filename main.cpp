#include <iostream>
#include <limits>
#include <chrono>
#include "PFSP_Structures/PFSP_Structures.h"

// TIP To <b>Run</b> code, press <shortcut actionId="Run"/> or click the <icon src="AllIcons.Actions.Execute"/> icon in the gutter.
int main() {

    ProblemInstance instance;
    instance.loadFromFile("Data/ta20_5_0.txt");

    Individual greedyResult = Solver::runGreedy(instance);
    Individual randomSearchResult = Solver::runRandomSearch(instance, instance.numJobs * instance.numJobs);
    Individual geneticSearchResult = Solver::runGeneticSearch(instance,20, 5000);


    printf("Greedy Search Result: %ld , randomSearchResult: %ld, geneticSearchResult: %ld", greedyResult.fitness, randomSearchResult.fitness, geneticSearchResult.fitness);
    return 0;
}
//## RANDOM SOLVE
// instance.generateRandom(100, 100);
//
// printf("Generated a random 10 x 5 problem.\n");
//
// Individual bestIndividual;
// long long bestFitness = std::numeric_limits<long long>::max();
//
// //measuring time for how long it takes to find a solution
// auto startTime = std::chrono::high_resolution_clock::now();
//
//
// int iterations = 1000;
// for (int i = 0; i < iterations; ++i) {
//     Individual candidate;
//
//     candidate.generateRandom(instance.numJobs);
//     candidate.calculateFitness(instance);
//
//     if (candidate.fitness < bestFitness) {
//         bestFitness = candidate.fitness;
//         bestIndividual = candidate;
//     }
// }
//
// auto endTime = std::chrono::high_resolution_clock::now();
//
// std::chrono::duration<double> durationMs = endTime - startTime;
//
// printf("\n--- Results ---\n");
// printf("Best Fitness Found: %lld\n", bestFitness);
// printf("Execution Time:     %.4f ms\n", durationMs.count());
// printf("Avg Time per Eval:  %.4f ms\n", durationMs.count() / iterations);
// printf("Best Job Sequence: ");
// for (int id : bestIndividual.jobs) printf("%d ", id);
// printf("\n");