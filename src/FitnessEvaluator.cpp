#include "FitnessEvaluator.h"
#include <unordered_set>
#include <unordered_map>
#include <cmath>

namespace timetable {

FitnessEvaluator::FitnessEvaluator(const SchoolData& data) : data(data) {}

void FitnessEvaluator::evaluate(Chromosome& chromosome) {
    chromosome.hardViolations = countHardViolations(chromosome);
    chromosome.softViolations = countSoftViolations(chromosome);
    
    // Fitness formula: higher is better
    // Heavy penalty for hard violations, lighter for soft
    chromosome.fitness = 1000.0 
                        - (chromosome.hardViolations * 100.0) 
                        - (chromosome.softViolations * 5.0);
    
    // Ensure non-negative
    if (chromosome.fitness < 0) chromosome.fitness = 0;
}

void FitnessEvaluator::evaluatePopulation(Population& population) {
    for (int i = 0; i < population.size(); ++i) {
        evaluate(population[i]);
    }
}

int FitnessEvaluator::countHardViolations(const Chromosome& chromosome) const {
    int violations = 0;
    violations += checkTeacherConflicts(chromosome);
    violations += checkRoomConflicts(chromosome);
    violations += checkTeacherQualification(chromosome);
    violations += checkRequiredSubjects(chromosome);
    return violations;
}

int FitnessEvaluator::countSoftViolations(const Chromosome& chromosome) const {
    int violations = 0;
    violations += checkTeacherGaps(chromosome);
    violations += checkClassGaps(chromosome);
    violations += checkSubjectDistribution(chromosome);
    return violations;
}

// Check if any teacher is assigned to multiple classes at the same time
int FitnessEvaluator::checkTeacherConflicts(const Chromosome& chrom) const {
    int violations = 0;
    
    for (int day = 0; day < chrom.numDays(); ++day) {
        for (int period = 0; period < chrom.numPeriods(); ++period) {
            std::unordered_set<int> usedTeachers;
            
            for (int cls = 0; cls < chrom.numClasses(); ++cls) {
                const Gene& gene = chrom.at(cls, day, period);
                if (!gene.isEmpty()) {
                    if (usedTeachers.count(gene.teacherId)) {
                        violations++;
                    } else {
                        usedTeachers.insert(gene.teacherId);
                    }
                }
            }
        }
    }
    
    return violations;
}

// Check if any room is used by multiple classes at the same time
int FitnessEvaluator::checkRoomConflicts(const Chromosome& chrom) const {
    int violations = 0;
    
    for (int day = 0; day < chrom.numDays(); ++day) {
        for (int period = 0; period < chrom.numPeriods(); ++period) {
            std::unordered_set<int> usedRooms;
            
            for (int cls = 0; cls < chrom.numClasses(); ++cls) {
                const Gene& gene = chrom.at(cls, day, period);
                if (!gene.isEmpty()) {
                    if (usedRooms.count(gene.roomId)) {
                        violations++;
                    } else {
                        usedRooms.insert(gene.roomId);
                    }
                }
            }
        }
    }
    
    return violations;
}

// Check if assigned teachers can teach their assigned subjects
int FitnessEvaluator::checkTeacherQualification(const Chromosome& chrom) const {
    int violations = 0;
    
    for (int cls = 0; cls < chrom.numClasses(); ++cls) {
        for (int day = 0; day < chrom.numDays(); ++day) {
            for (int period = 0; period < chrom.numPeriods(); ++period) {
                const Gene& gene = chrom.at(cls, day, period);
                if (!gene.isEmpty()) {
                    if (!data.canTeach(gene.teacherId, gene.subjectId)) {
                        violations++;
                    }
                }
            }
        }
    }
    
    return violations;
}

// Check if each class gets all required subject hours
int FitnessEvaluator::checkRequiredSubjects(const Chromosome& chrom) const {
    int violations = 0;
    
    for (size_t clsIdx = 0; clsIdx < data.classes.size(); ++clsIdx) {
        const Class& cls = data.classes[clsIdx];
        std::unordered_map<int, int> subjectHours;
        
        // Count actual hours
        for (int day = 0; day < chrom.numDays(); ++day) {
            for (int period = 0; period < chrom.numPeriods(); ++period) {
                const Gene& gene = chrom.at(static_cast<int>(clsIdx), day, period);
                if (!gene.isEmpty()) {
                    subjectHours[gene.subjectId]++;
                }
            }
        }
        
        // Check required hours
        for (int subjectId : cls.requiredSubjectIds) {
            auto it = data.subjectIndex.find(subjectId);
            if (it != data.subjectIndex.end()) {
                int required = data.subjects[it->second].hoursPerWeek;
                int actual = subjectHours[subjectId];
                if (actual < required) {
                    violations += (required - actual);
                }
            }
        }
    }
    
    return violations;
}

// Soft: Minimize gaps in teacher schedules
int FitnessEvaluator::checkTeacherGaps(const Chromosome& chrom) const {
    int totalGaps = 0;
    
    for (const auto& teacher : data.teachers) {
        for (int day = 0; day < chrom.numDays(); ++day) {
            int firstPeriod = -1;
            int lastPeriod = -1;
            int busyPeriods = 0;
            
            for (int period = 0; period < chrom.numPeriods(); ++period) {
                bool teaching = false;
                for (int cls = 0; cls < chrom.numClasses(); ++cls) {
                    const Gene& gene = chrom.at(cls, day, period);
                    if (!gene.isEmpty() && gene.teacherId == teacher.id) {
                        teaching = true;
                        break;
                    }
                }
                
                if (teaching) {
                    if (firstPeriod == -1) firstPeriod = period;
                    lastPeriod = period;
                    busyPeriods++;
                }
            }
            
            if (firstPeriod != -1 && lastPeriod != -1) {
                int span = lastPeriod - firstPeriod + 1;
                totalGaps += (span - busyPeriods);  // gaps = span - actual teaching
            }
        }
    }
    
    return totalGaps;
}

// Soft: Minimize gaps in class schedules
int FitnessEvaluator::checkClassGaps(const Chromosome& chrom) const {
    int totalGaps = 0;
    
    for (int cls = 0; cls < chrom.numClasses(); ++cls) {
        for (int day = 0; day < chrom.numDays(); ++day) {
            int firstPeriod = -1;
            int lastPeriod = -1;
            int busyPeriods = 0;
            
            for (int period = 0; period < chrom.numPeriods(); ++period) {
                const Gene& gene = chrom.at(cls, day, period);
                if (!gene.isEmpty()) {
                    if (firstPeriod == -1) firstPeriod = period;
                    lastPeriod = period;
                    busyPeriods++;
                }
            }
            
            if (firstPeriod != -1 && lastPeriod != -1) {
                int span = lastPeriod - firstPeriod + 1;
                totalGaps += (span - busyPeriods);
            }
        }
    }
    
    return totalGaps;
}

// Soft: Encourage even distribution of subjects across the week
int FitnessEvaluator::checkSubjectDistribution(const Chromosome& chrom) const {
    int violations = 0;
    
    for (int cls = 0; cls < chrom.numClasses(); ++cls) {
        // Count subject occurrences per day
        std::unordered_map<int, std::vector<int>> subjectDays;
        
        for (int day = 0; day < chrom.numDays(); ++day) {
            std::unordered_set<int> daySubjects;
            for (int period = 0; period < chrom.numPeriods(); ++period) {
                const Gene& gene = chrom.at(cls, day, period);
                if (!gene.isEmpty()) {
                    daySubjects.insert(gene.subjectId);
                }
            }
            for (int subj : daySubjects) {
                subjectDays[subj].push_back(day);
            }
        }
        
        // Penalize subjects that appear multiple times on the same day
        for (int day = 0; day < chrom.numDays(); ++day) {
            std::unordered_map<int, int> subjectCount;
            for (int period = 0; period < chrom.numPeriods(); ++period) {
                const Gene& gene = chrom.at(cls, day, period);
                if (!gene.isEmpty()) {
                    subjectCount[gene.subjectId]++;
                }
            }
            
            for (const auto& [subj, count] : subjectCount) {
                if (count > 2) {  // More than 2 periods of same subject per day
                    violations += (count - 2);
                }
            }
        }
    }
    
    return violations;
}

} // namespace timetable
