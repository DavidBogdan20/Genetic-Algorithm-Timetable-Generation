#pragma once

#include "Timetable.h"

namespace timetable {

class FitnessEvaluator {
public:
    explicit FitnessEvaluator(const SchoolData& data);
    
    // Main evaluation function
    void evaluate(Chromosome& chromosome);
    
    // Calculate fitness for a population (can be called in parallel)
    void evaluatePopulation(Population& population);
    
    // Get constraint violation details
    int countHardViolations(const Chromosome& chromosome) const;
    int countSoftViolations(const Chromosome& chromosome) const;
    
private:
    const SchoolData& data;
    
    // Hard constraint checkers
    int checkTeacherConflicts(const Chromosome& chrom) const;
    int checkRoomConflicts(const Chromosome& chrom) const;
    int checkTeacherQualification(const Chromosome& chrom) const;
    int checkRequiredSubjects(const Chromosome& chrom) const;
    
    // Soft constraint checkers
    int checkTeacherGaps(const Chromosome& chrom) const;
    int checkClassGaps(const Chromosome& chrom) const;
    int checkSubjectDistribution(const Chromosome& chrom) const;
};

} // namespace timetable
