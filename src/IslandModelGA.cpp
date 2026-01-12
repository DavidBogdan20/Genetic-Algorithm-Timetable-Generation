#include "IslandModelGA.h"
#include <iostream>
#include <algorithm>

namespace timetable {

IslandModelGA::IslandModelGA(SchoolData& data, int argc, char* argv[])
    : GeneticAlgorithm(data), mpiInitializedHere(false) {
    
    int initialized;
    MPI_Initialized(&initialized);
    
    if (!initialized) {
        MPI_Init(&argc, &argv);
        mpiInitializedHere = true;
    }
    
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &numProcesses);
    
    // Adjust population size per island
    data.config.populationSize = data.config.populationSize / numProcesses;
    if (data.config.populationSize < 10) {
        data.config.populationSize = 10;  // Minimum population per island
    }
}

IslandModelGA::~IslandModelGA() {
    if (mpiInitializedHere) {
        MPI_Finalize();
    }
}

int IslandModelGA::getSerializedSize() const {
    // Size: numClasses * numDays * numPeriods * 3 (teacher, subject, room) + 1 (fitness)
    int numClasses = static_cast<int>(data.classes.size());
    int days = data.config.daysPerWeek;
    int periods = data.config.periodsPerDay;
    return numClasses * days * periods * 3 + 1;
}

std::vector<double> IslandModelGA::serializeChromosome(const Chromosome& chrom) const {
    std::vector<double> result;
    result.push_back(chrom.fitness);
    
    for (int cls = 0; cls < chrom.numClasses(); ++cls) {
        for (int day = 0; day < chrom.numDays(); ++day) {
            for (int period = 0; period < chrom.numPeriods(); ++period) {
                const Gene& gene = chrom.at(cls, day, period);
                result.push_back(static_cast<double>(gene.teacherId));
                result.push_back(static_cast<double>(gene.subjectId));
                result.push_back(static_cast<double>(gene.roomId));
            }
        }
    }
    
    return result;
}

Chromosome IslandModelGA::deserializeChromosome(const std::vector<double>& buffer) const {
    int numClasses = static_cast<int>(data.classes.size());
    int days = data.config.daysPerWeek;
    int periods = data.config.periodsPerDay;
    
    Chromosome chrom(numClasses, days, periods);
    chrom.fitness = buffer[0];
    
    int idx = 1;
    for (int cls = 0; cls < numClasses; ++cls) {
        for (int day = 0; day < days; ++day) {
            for (int period = 0; period < periods; ++period) {
                Gene& gene = chrom.at(cls, day, period);
                gene.teacherId = static_cast<int>(buffer[idx++]);
                gene.subjectId = static_cast<int>(buffer[idx++]);
                gene.roomId = static_cast<int>(buffer[idx++]);
            }
        }
    }
    
    return chrom;
}

void IslandModelGA::migrate() {
    if (numProcesses <= 1) return;
    
    // Ring topology: send to next, receive from previous
    int nextRank = (rank + 1) % numProcesses;
    int prevRank = (rank - 1 + numProcesses) % numProcesses;
    
    population.sortByFitness();
    
    int serializedSize = getSerializedSize();
    int migrationCount = data.config.migrationCount;
    
    // Prepare migrants (best individuals)
    std::vector<double> sendBuffer;
    for (int i = 0; i < migrationCount; ++i) {
        auto chromData = serializeChromosome(population[i]);
        sendBuffer.insert(sendBuffer.end(), chromData.begin(), chromData.end());
    }
    
    std::vector<double> recvBuffer(serializedSize * migrationCount);
    
    // Non-blocking send/receive
    MPI_Request requests[2];
    MPI_Isend(sendBuffer.data(), static_cast<int>(sendBuffer.size()), MPI_DOUBLE, 
              nextRank, 0, MPI_COMM_WORLD, &requests[0]);
    MPI_Irecv(recvBuffer.data(), static_cast<int>(recvBuffer.size()), MPI_DOUBLE, 
              prevRank, 0, MPI_COMM_WORLD, &requests[1]);
    
    MPI_Waitall(2, requests, MPI_STATUSES_IGNORE);
    
    // Replace worst individuals with migrants
    for (int i = 0; i < migrationCount; ++i) {
        std::vector<double> chromData(recvBuffer.begin() + i * serializedSize,
                                       recvBuffer.begin() + (i + 1) * serializedSize);
        Chromosome migrant = deserializeChromosome(chromData);
        
        // Replace worst individual
        int replaceIdx = population.size() - 1 - i;
        if (replaceIdx >= 0) {
            population[replaceIdx] = migrant;
        }
    }
}

void IslandModelGA::gatherBestSolution() {
    population.sortByFitness();
    Chromosome localBest = population.best();
    
    int serializedSize = getSerializedSize();
    std::vector<double> localData = serializeChromosome(localBest);
    
    std::vector<double> allData;
    if (isMaster()) {
        allData.resize(serializedSize * numProcesses);
    }
    
    MPI_Gather(localData.data(), serializedSize, MPI_DOUBLE,
               allData.data(), serializedSize, MPI_DOUBLE,
               0, MPI_COMM_WORLD);
    
    if (isMaster()) {
        // Find global best
        double globalBestFitness = localBest.fitness;
        int globalBestIdx = 0;
        
        for (int i = 0; i < numProcesses; ++i) {
            double fitness = allData[i * serializedSize];  // First element is fitness
            if (fitness > globalBestFitness) {
                globalBestFitness = fitness;
                globalBestIdx = i;
            }
        }
        
        // Deserialize global best
        std::vector<double> bestData(allData.begin() + globalBestIdx * serializedSize,
                                      allData.begin() + (globalBestIdx + 1) * serializedSize);
        Chromosome globalBest = deserializeChromosome(bestData);
        
        // Evaluate to get violation counts
        evaluator.evaluate(globalBest);
        population[0] = globalBest;
    }
}

Chromosome IslandModelGA::evolve() {
    if (isMaster()) {
        std::cout << "Starting Island Model GA with " << numProcesses << " islands\n";
        std::cout << "Population per island: " << data.config.populationSize << "\n";
        std::cout << "Total population: " << data.config.populationSize * numProcesses << "\n";
        std::cout << "Migration interval: " << data.config.migrationInterval << " generations\n\n";
    }
    
    initializePopulation();
    
    for (currentGeneration = 0; currentGeneration < data.config.generations; ++currentGeneration) {
        // Local evolution
        evaluator.evaluatePopulation(population);
        population.sortByFitness();
        
        // Report progress from master
        if (isMaster() && (currentGeneration % 100 == 0 || currentGeneration == data.config.generations - 1)) {
            const Chromosome& best = population.best();
            std::cout << "Gen " << currentGeneration 
                      << " | Island 0 best fitness: " << best.fitness 
                      << " | Hard violations: " << best.hardViolations << "\n";
        }
        
        // Migration every N generations
        if (currentGeneration > 0 && currentGeneration % data.config.migrationInterval == 0) {
            migrate();
            if (isMaster()) {
                std::cout << "  [Migration occurred at generation " << currentGeneration << "]\n";
            }
        }
        
        // Check if any island found valid solution
        int localValid = (population.best().hardViolations == 0) ? 1 : 0;
        int globalValid = 0;
        MPI_Allreduce(&localValid, &globalValid, 1, MPI_INT, MPI_MAX, MPI_COMM_WORLD);
        
        if (globalValid) {
            if (isMaster()) {
                std::cout << "\nValid solution found at generation " << currentGeneration << "!\n";
            }
            break;
        }
        
        // Create next generation locally
        nextGeneration();
    }
    
    // Gather best solutions from all islands
    gatherBestSolution();
    
    if (isMaster()) {
        const Chromosome& best = population.best();
        std::cout << "\nFinal result:\n";
        std::cout << "  Fitness: " << best.fitness << "\n";
        std::cout << "  Hard violations: " << best.hardViolations << "\n";
        std::cout << "  Soft violations: " << best.softViolations << "\n";
    }
    
    return population.best();
}

} // namespace timetable
