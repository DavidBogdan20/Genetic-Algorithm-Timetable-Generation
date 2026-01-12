#pragma once

#include "GeneticAlgorithm.h"
#include <mpi.h>

namespace timetable {

class IslandModelGA : public GeneticAlgorithm {
public:
    IslandModelGA(SchoolData& data, int argc, char* argv[]);
    ~IslandModelGA();
    
    // Override evolution for island model
    Chromosome evolve();
    
    // Island-specific operations
    void migrate();
    void gatherBestSolution();
    
    // MPI info
    int getRank() const { return rank; }
    int getNumProcesses() const { return numProcesses; }
    bool isMaster() const { return rank == 0; }
    
private:
    int rank;
    int numProcesses;
    bool mpiInitializedHere;
    
    // Serialization helpers for MPI
    std::vector<double> serializeChromosome(const Chromosome& chrom) const;
    Chromosome deserializeChromosome(const std::vector<double>& data) const;
    int getSerializedSize() const;
};

} // namespace timetable
