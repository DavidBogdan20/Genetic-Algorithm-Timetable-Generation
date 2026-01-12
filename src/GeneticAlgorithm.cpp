#include "GeneticAlgorithm.h"
#include <algorithm>
#include <iostream>

namespace timetable {

GeneticAlgorithm::GeneticAlgorithm(SchoolData& data) 
    : data(data), evaluator(data) {
    data.buildIndexMaps();
}

Chromosome GeneticAlgorithm::evolve() {
    initializePopulation();
    
    for (currentGeneration = 0; currentGeneration < data.config.generations; ++currentGeneration) {
        // Evaluate all individuals
        evaluator.evaluatePopulation(population);
        population.sortByFitness();
        
        // Report progress
        if (progressCallback) {
            const Chromosome& best = population.best();
            progressCallback(currentGeneration, best.fitness, best.hardViolations);
        }
        
        // Check termination (found perfect solution)
        if (population.best().hardViolations == 0) {
            std::cout << "Found valid solution at generation " << currentGeneration << std::endl;
            break;
        }
        
        // Create next generation
        nextGeneration();
    }
    
    // Final evaluation
    evaluator.evaluatePopulation(population);
    population.sortByFitness();
    
    return population.best();
}

void GeneticAlgorithm::initializePopulation() {
    population.resize(data.config.populationSize);
    
    for (int i = 0; i < population.size(); ++i) {
        population[i] = createRandomChromosome();
    }
}

Chromosome GeneticAlgorithm::createRandomChromosome() {
    int numClasses = static_cast<int>(data.classes.size());
    int days = data.config.daysPerWeek;
    int periods = data.config.periodsPerDay;
    
    Chromosome chrom(numClasses, days, periods);
    
    // For each class, schedule their required subjects
    for (size_t clsIdx = 0; clsIdx < data.classes.size(); ++clsIdx) {
        const Class& cls = data.classes[clsIdx];
        
        // Collect all slots to fill
        std::vector<std::pair<int, int>> slots;  // (day, period)
        for (int d = 0; d < days; ++d) {
            for (int p = 0; p < periods; ++p) {
                slots.push_back({d, p});
            }
        }
        
        // Shuffle slots for randomness
        auto& rng = RandomGenerator::instance();
        for (size_t i = slots.size() - 1; i > 0; --i) {
            size_t j = rng.randInt(0, static_cast<int>(i));
            std::swap(slots[i], slots[j]);
        }
        
        // Assign required subjects
        size_t slotIdx = 0;
        for (int subjectId : cls.requiredSubjectIds) {
            auto it = data.subjectIndex.find(subjectId);
            if (it == data.subjectIndex.end()) continue;
            
            int hoursNeeded = data.subjects[it->second].hoursPerWeek;
            
            for (int h = 0; h < hoursNeeded && slotIdx < slots.size(); ++h, ++slotIdx) {
                Gene gene;
                gene.subjectId = subjectId;
                gene.teacherId = selectRandomTeacher(subjectId);
                gene.roomId = selectRandomRoom();
                
                int day = slots[slotIdx].first;
                int period = slots[slotIdx].second;
                chrom.at(static_cast<int>(clsIdx), day, period) = gene;
            }
        }
    }
    
    return chrom;
}

Gene GeneticAlgorithm::createRandomGene(int classIdx) {
    Gene gene;
    
    if (classIdx < 0 || classIdx >= static_cast<int>(data.classes.size())) {
        return gene;  // Empty gene
    }
    
    const Class& cls = data.classes[classIdx];
    if (cls.requiredSubjectIds.empty()) {
        return gene;
    }
    
    auto& rng = RandomGenerator::instance();
    int subjectIdx = rng.randInt(0, static_cast<int>(cls.requiredSubjectIds.size()) - 1);
    gene.subjectId = cls.requiredSubjectIds[subjectIdx];
    gene.teacherId = selectRandomTeacher(gene.subjectId);
    gene.roomId = selectRandomRoom();
    
    return gene;
}

int GeneticAlgorithm::selectRandomTeacher(int subjectId) {
    std::vector<int> qualified;
    
    for (const auto& teacher : data.teachers) {
        if (std::find(teacher.subjectIds.begin(), teacher.subjectIds.end(), subjectId) 
            != teacher.subjectIds.end()) {
            qualified.push_back(teacher.id);
        }
    }
    
    if (qualified.empty()) {
        // Fallback: return first teacher (will cause violation)
        return data.teachers.empty() ? -1 : data.teachers[0].id;
    }
    
    auto& rng = RandomGenerator::instance();
    return qualified[rng.randInt(0, static_cast<int>(qualified.size()) - 1)];
}

int GeneticAlgorithm::selectRandomRoom() {
    if (data.rooms.empty()) return -1;
    
    auto& rng = RandomGenerator::instance();
    return data.rooms[rng.randInt(0, static_cast<int>(data.rooms.size()) - 1)].id;
}

Chromosome GeneticAlgorithm::selection() {
    // Tournament selection
    auto& rng = RandomGenerator::instance();
    int bestIdx = rng.randInt(0, population.size() - 1);
    
    for (int i = 1; i < data.config.tournamentSize; ++i) {
        int idx = rng.randInt(0, population.size() - 1);
        if (population[idx].fitness > population[bestIdx].fitness) {
            bestIdx = idx;
        }
    }
    
    return population[bestIdx];
}

Chromosome GeneticAlgorithm::crossover(const Chromosome& parent1, const Chromosome& parent2) {
    auto& rng = RandomGenerator::instance();
    
    if (rng.randDouble() > data.config.crossoverRate) {
        // No crossover, return copy of better parent
        return parent1.fitness >= parent2.fitness ? parent1 : parent2;
    }
    
    // Two-point crossover on class level
    Chromosome child = parent1;  // Start with parent1
    
    if (child.numClasses() <= 1) return child;
    
    int point1 = rng.randInt(0, child.numClasses() - 1);
    int point2 = rng.randInt(point1, child.numClasses() - 1);
    
    // Copy class schedules from parent2 between crossover points
    for (int cls = point1; cls <= point2; ++cls) {
        for (int day = 0; day < child.numDays(); ++day) {
            for (int period = 0; period < child.numPeriods(); ++period) {
                child.at(cls, day, period) = parent2.at(cls, day, period);
            }
        }
    }
    
    return child;
}

void GeneticAlgorithm::mutate(Chromosome& chromosome) {
    auto& rng = RandomGenerator::instance();
    
    if (rng.randDouble() > data.config.mutationRate) {
        return;  // No mutation
    }
    
    // Random mutation type
    int mutationType = rng.randInt(0, 2);
    
    int cls = rng.randInt(0, chromosome.numClasses() - 1);
    int day1 = rng.randInt(0, chromosome.numDays() - 1);
    int period1 = rng.randInt(0, chromosome.numPeriods() - 1);
    
    switch (mutationType) {
        case 0: {
            // Swap two lessons within same class
            int day2 = rng.randInt(0, chromosome.numDays() - 1);
            int period2 = rng.randInt(0, chromosome.numPeriods() - 1);
            std::swap(chromosome.at(cls, day1, period1), chromosome.at(cls, day2, period2));
            break;
        }
        case 1: {
            // Change room assignment
            Gene& gene = chromosome.at(cls, day1, period1);
            if (!gene.isEmpty()) {
                gene.roomId = selectRandomRoom();
            }
            break;
        }
        case 2: {
            // Change teacher (keeping same subject)
            Gene& gene = chromosome.at(cls, day1, period1);
            if (!gene.isEmpty()) {
                gene.teacherId = selectRandomTeacher(gene.subjectId);
            }
            break;
        }
    }
}

void GeneticAlgorithm::nextGeneration() {
    Population newPopulation(data.config.populationSize);
    
    // Elitism: keep best individuals
    population.sortByFitness();
    for (int i = 0; i < data.config.eliteCount && i < population.size(); ++i) {
        newPopulation[i] = population[i];
    }
    
    // Fill rest with offspring
    for (int i = data.config.eliteCount; i < data.config.populationSize; ++i) {
        Chromosome parent1 = selection();
        Chromosome parent2 = selection();
        Chromosome child = crossover(parent1, parent2);
        mutate(child);
        newPopulation[i] = child;
    }
    
    population = std::move(newPopulation);
}

} // namespace timetable
