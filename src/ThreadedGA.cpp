#include "ThreadedGA.h"
#include <iostream>

namespace timetable {

ThreadedGeneticAlgorithm::ThreadedGeneticAlgorithm(SchoolData& data) 
    : GeneticAlgorithm(data), numThreads(data.config.numThreads) {
    if (numThreads <= 0) {
        numThreads = std::thread::hardware_concurrency();
        if (numThreads == 0) numThreads = 4;  // Fallback
    }
}

void ThreadedGeneticAlgorithm::evaluateChunk(int start, int end) {
    FitnessEvaluator localEvaluator(data);
    for (int i = start; i < end; ++i) {
        localEvaluator.evaluate(population[i]);
    }
}

void ThreadedGeneticAlgorithm::evaluatePopulationParallel() {
    int popSize = population.size();
    int chunkSize = popSize / numThreads;
    
    std::vector<std::thread> threads;
    threads.reserve(numThreads);
    
    for (int t = 0; t < numThreads; ++t) {
        int start = t * chunkSize;
        int end = (t == numThreads - 1) ? popSize : start + chunkSize;
        
        threads.emplace_back([this, start, end]() {
            evaluateChunk(start, end);
        });
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
}

Chromosome ThreadedGeneticAlgorithm::evolve() {
    std::cout << "Starting Threaded GA with " << numThreads << " threads\n";
    std::cout << "Population size: " << data.config.populationSize << "\n";
    std::cout << "Generations: " << data.config.generations << "\n\n";
    
    initializePopulation();
    
    for (currentGeneration = 0; currentGeneration < data.config.generations; ++currentGeneration) {
        // Parallel fitness evaluation - main speedup point
        evaluatePopulationParallel();
        population.sortByFitness();
        
        // Report progress every 100 generations
        if (currentGeneration % 100 == 0 || currentGeneration == data.config.generations - 1) {
            const Chromosome& best = population.best();
            std::cout << "Gen " << currentGeneration 
                      << " | Best fitness: " << best.fitness 
                      << " | Hard violations: " << best.hardViolations
                      << " | Soft violations: " << best.softViolations << "\n";
        }
        
        // Report via callback
        if (progressCallback) {
            const Chromosome& best = population.best();
            progressCallback(currentGeneration, best.fitness, best.hardViolations);
        }
        
        // Check termination
        if (population.best().hardViolations == 0) {
            std::cout << "\nFound valid solution at generation " << currentGeneration << "!\n";
            break;
        }
        
        // Next generation (still sequential - less compute-heavy)
        nextGeneration();
    }
    
    // Final evaluation
    evaluatePopulationParallel();
    population.sortByFitness();
    
    return population.best();
}

} // namespace timetable
