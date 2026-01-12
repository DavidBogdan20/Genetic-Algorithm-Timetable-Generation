#include "Timetable.h"
#include <algorithm>
#include <chrono>
#include <thread>

namespace timetable {

// ============================================================================
// Chromosome Implementation
// ============================================================================

Chromosome::Chromosome(int numClasses, int days, int periods) {
    schedule.resize(numClasses);
    for (auto& classSchedule : schedule) {
        classSchedule.resize(days);
        for (auto& daySchedule : classSchedule) {
            daySchedule.resize(periods);
        }
    }
}

Gene& Chromosome::at(int classId, int day, int period) {
    return schedule[classId][day][period];
}

const Gene& Chromosome::at(int classId, int day, int period) const {
    return schedule[classId][day][period];
}

// ============================================================================
// SchoolData Implementation
// ============================================================================

void SchoolData::buildIndexMaps() {
    teacherIndex.clear();
    classIndex.clear();
    subjectIndex.clear();
    roomIndex.clear();
    
    for (size_t i = 0; i < teachers.size(); ++i) {
        teacherIndex[teachers[i].id] = static_cast<int>(i);
    }
    for (size_t i = 0; i < classes.size(); ++i) {
        classIndex[classes[i].id] = static_cast<int>(i);
    }
    for (size_t i = 0; i < subjects.size(); ++i) {
        subjectIndex[subjects[i].id] = static_cast<int>(i);
    }
    for (size_t i = 0; i < rooms.size(); ++i) {
        roomIndex[rooms[i].id] = static_cast<int>(i);
    }
}

bool SchoolData::canTeach(int teacherId, int subjectId) const {
    auto it = teacherIndex.find(teacherId);
    if (it == teacherIndex.end()) return false;
    
    const Teacher& teacher = teachers[it->second];
    return std::find(teacher.subjectIds.begin(), teacher.subjectIds.end(), subjectId) 
           != teacher.subjectIds.end();
}

// ============================================================================
// Population Implementation
// ============================================================================

Population::Population(int size) {
    individuals.resize(size);
}

Chromosome& Population::best() {
    return *std::max_element(individuals.begin(), individuals.end(),
        [](const Chromosome& a, const Chromosome& b) {
            return a.fitness < b.fitness;
        });
}

const Chromosome& Population::best() const {
    return *std::max_element(individuals.begin(), individuals.end(),
        [](const Chromosome& a, const Chromosome& b) {
            return a.fitness < b.fitness;
        });
}

void Population::sortByFitness() {
    std::sort(individuals.begin(), individuals.end(),
        [](const Chromosome& a, const Chromosome& b) {
            return a.fitness > b.fitness;  // Descending order
        });
}

// ============================================================================
// RandomGenerator Implementation
// ============================================================================

thread_local RandomGenerator* RandomGenerator::tlInstance = nullptr;

RandomGenerator& RandomGenerator::instance() {
    if (!tlInstance) {
        tlInstance = new RandomGenerator();
    }
    return *tlInstance;
}

RandomGenerator::RandomGenerator() {
    auto seed = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    seed ^= std::hash<std::thread::id>{}(std::this_thread::get_id());
    gen.seed(static_cast<unsigned int>(seed));
}

int RandomGenerator::randInt(int min, int max) {
    std::uniform_int_distribution<int> dist(min, max);
    return dist(gen);
}

double RandomGenerator::randDouble(double min, double max) {
    std::uniform_real_distribution<double> dist(min, max);
    return dist(gen);
}

} // namespace timetable
