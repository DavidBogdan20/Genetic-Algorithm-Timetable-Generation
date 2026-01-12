#pragma once

#include "Timetable.h"
#include "FitnessEvaluator.h"
#include <functional>

namespace timetable {

class GeneticAlgorithm {
public:
    GeneticAlgorithm(SchoolData& data);
    
    // Main evolution loop
    Chromosome evolve();
    
    // Individual GA operations (public for testing)
    void initializePopulation();
    Chromosome selection();
    Chromosome crossover(const Chromosome& parent1, const Chromosome& parent2);
    void mutate(Chromosome& chromosome);
    void nextGeneration();
    
    // Getters
    const Population& getPopulation() const { return population; }
    int getCurrentGeneration() const { return currentGeneration; }
    const Chromosome& getBest() const { return population.best(); }
    
    // Callback for progress reporting
    using ProgressCallback = std::function<void(int gen, double bestFitness, int hardViolations)>;
    void setProgressCallback(ProgressCallback cb) { progressCallback = cb; }
    
protected:
    SchoolData& data;
    Population population;
    FitnessEvaluator evaluator;
    int currentGeneration = 0;
    ProgressCallback progressCallback;
    
    // Helper methods
    Chromosome createRandomChromosome();
    Gene createRandomGene(int classIdx);
    int selectRandomTeacher(int subjectId);
    int selectRandomRoom();
};

} // namespace timetable
