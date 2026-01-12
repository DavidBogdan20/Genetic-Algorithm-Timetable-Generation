#pragma once

#include <vector>
#include <string>
#include <random>
#include <unordered_map>

namespace timetable {

// Forward declarations
struct Teacher;
struct Class;
struct Subject;
struct Room;

// ============================================================================
// Input Data Structures
// ============================================================================

struct Teacher {
    int id;
    std::string name;
    std::vector<int> subjectIds;  // Subjects this teacher can teach
};

struct Class {
    int id;
    std::string name;
    int studentCount;
    std::vector<int> requiredSubjectIds;  // Subjects this class needs
};

struct Subject {
    int id;
    std::string name;
    int hoursPerWeek;  // How many periods per week
};

struct Room {
    int id;
    std::string name;
    int capacity;
};

// ============================================================================
// Timetable Configuration
// ============================================================================

struct Config {
    int daysPerWeek = 5;
    int periodsPerDay = 8;
    int populationSize = 100;
    int generations = 1000;
    double mutationRate = 0.1;
    double crossoverRate = 0.8;
    int tournamentSize = 3;
    int eliteCount = 5;
    int migrationInterval = 20;   // For MPI: generations between migrations
    int migrationCount = 2;       // For MPI: individuals to migrate
    int numThreads = 4;           // For threaded version
};

// ============================================================================
// Gene and Chromosome
// ============================================================================

struct Gene {
    int teacherId = -1;   // -1 means empty slot
    int subjectId = -1;
    int roomId = -1;
    
    bool isEmpty() const { return teacherId == -1; }
    
    bool operator==(const Gene& other) const {
        return teacherId == other.teacherId && 
               subjectId == other.subjectId && 
               roomId == other.roomId;
    }
};

// A chromosome represents a complete timetable
// schedule[classId][day][period] = Gene
class Chromosome {
public:
    std::vector<std::vector<std::vector<Gene>>> schedule;
    double fitness = 0.0;
    int hardViolations = 0;
    int softViolations = 0;
    
    Chromosome() = default;
    Chromosome(int numClasses, int days, int periods);
    
    Gene& at(int classId, int day, int period);
    const Gene& at(int classId, int day, int period) const;
    
    int numClasses() const { return static_cast<int>(schedule.size()); }
    int numDays() const { return schedule.empty() ? 0 : static_cast<int>(schedule[0].size()); }
    int numPeriods() const { return (schedule.empty() || schedule[0].empty()) ? 0 : static_cast<int>(schedule[0][0].size()); }
};

// ============================================================================
// School Data Container
// ============================================================================

struct SchoolData {
    std::vector<Teacher> teachers;
    std::vector<Class> classes;
    std::vector<Subject> subjects;
    std::vector<Room> rooms;
    Config config;
    
    // Helper maps for quick lookups
    std::unordered_map<int, int> teacherIndex;  // id -> vector index
    std::unordered_map<int, int> classIndex;
    std::unordered_map<int, int> subjectIndex;
    std::unordered_map<int, int> roomIndex;
    
    void buildIndexMaps();
    bool canTeach(int teacherId, int subjectId) const;
};

// ============================================================================
// Population
// ============================================================================

class Population {
public:
    std::vector<Chromosome> individuals;
    
    Population() = default;
    Population(int size);
    
    Chromosome& operator[](int i) { return individuals[i]; }
    const Chromosome& operator[](int i) const { return individuals[i]; }
    
    int size() const { return static_cast<int>(individuals.size()); }
    void resize(int n) { individuals.resize(n); }
    
    Chromosome& best();
    const Chromosome& best() const;
    
    void sortByFitness();
};

// ============================================================================
// Utility Functions
// ============================================================================

// Thread-safe random number generator
class RandomGenerator {
public:
    static RandomGenerator& instance();
    
    int randInt(int min, int max);
    double randDouble(double min = 0.0, double max = 1.0);
    
private:
    RandomGenerator();
    std::mt19937 gen;
    static thread_local RandomGenerator* tlInstance;
};

} // namespace timetable
