#pragma once

#include "GeneticAlgorithm.h"
#include <thread>
#include <vector>
#include <mutex>
#include <atomic>

namespace timetable {

class ThreadedGeneticAlgorithm : public GeneticAlgorithm {
public:
    ThreadedGeneticAlgorithm(SchoolData& data);
    
    // Override evolution to use parallel fitness evaluation
    Chromosome evolve();
    
    // Parallel fitness evaluation
    void evaluatePopulationParallel();
    
private:
    int numThreads;
    
    // Worker function for parallel evaluation
    void evaluateChunk(int start, int end);
};

} // namespace timetable
