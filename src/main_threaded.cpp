#include "Timetable.h"
#include "ThreadedGA.h"
#include <iostream>
#include <chrono>
#include <cstdlib>

using namespace timetable;

// Create sample school data for testing
SchoolData createSampleData(int numThreads) {
    SchoolData data;
    
    // Configuration
    data.config.daysPerWeek = 5;
    data.config.periodsPerDay = 6;
    data.config.populationSize = 200;   // Larger population for threading
    data.config.generations = 1000;
    data.config.mutationRate = 0.15;
    data.config.crossoverRate = 0.8;
    data.config.tournamentSize = 3;
    data.config.eliteCount = 10;
    data.config.numThreads = numThreads;
    
    // Teachers (each teaches specific subjects)
    data.teachers = {
        {1, "John Smith", {1, 2}},      // Math, Physics
        {2, "Jane Doe", {3, 4}},        // English, Literature
        {3, "Bob Wilson", {5, 6}},      // Chemistry, Biology
        {4, "Alice Brown", {1}},        // Math
        {5, "Charlie Davis", {3}},      // English
    };
    
    // Subjects with hours per week
    data.subjects = {
        {1, "Math", 4},
        {2, "Physics", 3},
        {3, "English", 4},
        {4, "Literature", 2},
        {5, "Chemistry", 3},
        {6, "Biology", 2}
    };
    
    // Classes (student groups)
    data.classes = {
        {1, "Class 9A", 25, {1, 2, 3, 5}},       // Math, Physics, English, Chemistry
        {2, "Class 9B", 28, {1, 3, 4, 6}},       // Math, English, Literature, Biology
        {3, "Class 10A", 22, {1, 2, 3, 5, 6}},   // Math, Physics, English, Chemistry, Biology
        {4, "Class 10B", 26, {1, 3, 4, 5}}       // Math, English, Literature, Chemistry
    };
    
    // Rooms
    data.rooms = {
        {1, "Room 101", 30},
        {2, "Room 102", 30},
        {3, "Lab 1", 25},
        {4, "Lab 2", 25}
    };
    
    data.buildIndexMaps();
    return data;
}

void printTimetable(const Chromosome& chrom, const SchoolData& data) {
    std::cout << "\n=== GENERATED TIMETABLE ===\n";
    
    const char* dayNames[] = {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday"};
    
    for (size_t clsIdx = 0; clsIdx < data.classes.size(); ++clsIdx) {
        std::cout << "\n--- " << data.classes[clsIdx].name << " ---\n";
        std::cout << "         ";
        for (int p = 0; p < chrom.numPeriods(); ++p) {
            std::cout << "Period" << (p+1) << "    ";
        }
        std::cout << "\n";
        
        for (int day = 0; day < chrom.numDays(); ++day) {
            std::cout << dayNames[day] << std::string(9 - strlen(dayNames[day]), ' ');
            
            for (int period = 0; period < chrom.numPeriods(); ++period) {
                const Gene& gene = chrom.at(static_cast<int>(clsIdx), day, period);
                
                if (gene.isEmpty()) {
                    std::cout << "  ----    ";
                } else {
                    auto it = data.subjectIndex.find(gene.subjectId);
                    if (it != data.subjectIndex.end()) {
                        std::string name = data.subjects[it->second].name.substr(0, 6);
                        std::cout << "  " << name << std::string(8 - name.size(), ' ');
                    } else {
                        std::cout << "  ???     ";
                    }
                }
            }
            std::cout << "\n";
        }
    }
}

void printUsage(const char* programName) {
    std::cout << "Usage: " << programName << " [options]\n";
    std::cout << "Options:\n";
    std::cout << "  --threads N    Number of threads (default: auto-detect)\n";
    std::cout << "  --gens N       Number of generations (default: 1000)\n";
    std::cout << "  --pop N        Population size (default: 200)\n";
    std::cout << "  --help         Show this help\n";
}

int main(int argc, char* argv[]) {
    int numThreads = 0;  // 0 = auto-detect
    int generations = 1000;
    int populationSize = 200;
    
    // Parse command line arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--threads" && i + 1 < argc) {
            numThreads = std::atoi(argv[++i]);
        } else if (arg == "--gens" && i + 1 < argc) {
            generations = std::atoi(argv[++i]);
        } else if (arg == "--pop" && i + 1 < argc) {
            populationSize = std::atoi(argv[++i]);
        } else if (arg == "--help") {
            printUsage(argv[0]);
            return 0;
        }
    }
    
    std::cout << "===========================================\n";
    std::cout << "  School Timetable Generator (Threaded)\n";
    std::cout << "===========================================\n\n";
    
    // Create sample data
    SchoolData data = createSampleData(numThreads);
    data.config.generations = generations;
    data.config.populationSize = populationSize;
    
    std::cout << "Problem configuration:\n";
    std::cout << "  Teachers: " << data.teachers.size() << "\n";
    std::cout << "  Classes: " << data.classes.size() << "\n";
    std::cout << "  Subjects: " << data.subjects.size() << "\n";
    std::cout << "  Rooms: " << data.rooms.size() << "\n";
    std::cout << "  Time slots: " << data.config.daysPerWeek << " days x " 
              << data.config.periodsPerDay << " periods\n\n";
    
    // Run threaded GA
    ThreadedGeneticAlgorithm ga(data);
    
    auto startTime = std::chrono::high_resolution_clock::now();
    Chromosome best = ga.evolve();
    auto endTime = std::chrono::high_resolution_clock::now();
    
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    std::cout << "\n=== RESULTS ===\n";
    std::cout << "Time elapsed: " << duration.count() << " ms\n";
    std::cout << "Final fitness: " << best.fitness << "\n";
    std::cout << "Hard violations: " << best.hardViolations << "\n";
    std::cout << "Soft violations: " << best.softViolations << "\n";
    
    if (best.hardViolations == 0) {
        std::cout << "\nSUCCESS: Found a valid timetable!\n";
    } else {
        std::cout << "\nWARNING: Timetable has constraint violations.\n";
    }
    
    printTimetable(best, data);
    
    return 0;
}
