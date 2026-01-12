#include "Timetable.h"
#include "IslandModelGA.h"
#include <iostream>
#include <chrono>
#include <cstdlib>

using namespace timetable;

// Create sample school data for testing
SchoolData createSampleData() {
    SchoolData data;
    
    // Configuration
    data.config.daysPerWeek = 5;
    data.config.periodsPerDay = 6;
    data.config.populationSize = 200;   // Total, will be divided among islands
    data.config.generations = 1000;
    data.config.mutationRate = 0.15;
    data.config.crossoverRate = 0.8;
    data.config.tournamentSize = 3;
    data.config.eliteCount = 5;
    data.config.migrationInterval = 20;
    data.config.migrationCount = 2;
    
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

int main(int argc, char* argv[]) {
    // Create sample data
    SchoolData data = createSampleData();
    
    // Parse optional command line args
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--gens" && i + 1 < argc) {
            data.config.generations = std::atoi(argv[++i]);
        } else if (arg == "--pop" && i + 1 < argc) {
            data.config.populationSize = std::atoi(argv[++i]);
        } else if (arg == "--migrate" && i + 1 < argc) {
            data.config.migrationInterval = std::atoi(argv[++i]);
        }
    }
    
    // Create island model GA (handles MPI init)
    IslandModelGA ga(data, argc, argv);
    
    if (ga.isMaster()) {
        std::cout << "===========================================\n";
        std::cout << "  School Timetable Generator (MPI Island)\n";
        std::cout << "===========================================\n\n";
        
        std::cout << "Problem configuration:\n";
        std::cout << "  Teachers: " << data.teachers.size() << "\n";
        std::cout << "  Classes: " << data.classes.size() << "\n";
        std::cout << "  Subjects: " << data.subjects.size() << "\n";
        std::cout << "  Rooms: " << data.rooms.size() << "\n";
        std::cout << "  Time slots: " << data.config.daysPerWeek << " days x " 
                  << data.config.periodsPerDay << " periods\n\n";
    }
    
    auto startTime = std::chrono::high_resolution_clock::now();
    Chromosome best = ga.evolve();
    auto endTime = std::chrono::high_resolution_clock::now();
    
    if (ga.isMaster()) {
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
        
        std::cout << "\n=== TIMING ===\n";
        std::cout << "Time elapsed: " << duration.count() << " ms\n";
        
        if (best.hardViolations == 0) {
            std::cout << "\nSUCCESS: Found a valid timetable!\n";
        } else {
            std::cout << "\nWARNING: Timetable has constraint violations.\n";
        }
        
        printTimetable(best, data);
    }
    
    return 0;
}
