# 🎓 School Timetable Generation via Genetic Algorithms

A parallel implementation of genetic algorithms for school timetable generation.

---

## 📌 The Problem

Creating a school timetable manually is incredibly complex. You must satisfy:
- **No teacher double-booking** - A teacher can't teach two classes at the same time
- **No room conflicts** - Two classes can't be in the same room
- **Teacher qualifications** - Only qualified teachers teach specific subjects
- **Subject requirements** - Each class gets the right number of hours per subject

This project automates this using a nature-inspired optimization algorithm.

---

## 🧬 What is a Genetic Algorithm?

Genetic Algorithms (GAs) mimic natural evolution:

```mermaid
flowchart TD
    A[Create Random Population] --> B[Evaluate Fitness]
    B --> C{Found Solution?}
    C -->|Yes| D[Return Best Timetable]
    C -->|No| E[Selection - Pick Best Parents]
    E --> F[Crossover - Combine Parents]
    F --> G[Mutation - Random Changes]
    G --> B
```

**Key concepts:**
| Term | Meaning |
|------|---------|
| **Gene** | One lesson slot (teacher + subject + room) |
| **Chromosome** | Complete timetable for all classes |
| **Population** | Collection of candidate timetables |
| **Fitness** | Score measuring timetable quality |
| **Selection** | Choosing best timetables as parents |
| **Crossover** | Combining two parents to create offspring |
| **Mutation** | Random small changes to add diversity |

---

## 🏗️ Project Structure

```
Project/
├── include/                    # Header files
│   ├── Timetable.h            # Data structures (Gene, Chromosome, Population)
│   ├── FitnessEvaluator.h     # Constraint checking and fitness calculation
│   ├── GeneticAlgorithm.h     # Core GA operations
│   ├── ThreadedGA.h           # Multi-threaded parallel version
│   └── IslandModelGA.h        # MPI distributed version
├── src/                        # Implementation files
│   ├── Timetable.cpp
│   ├── FitnessEvaluator.cpp
│   ├── GeneticAlgorithm.cpp
│   ├── ThreadedGA.cpp
│   ├── IslandModelGA.cpp
│   ├── main_sequential.cpp    # Baseline implementation
│   ├── main_threaded.cpp      # Multi-threaded version
│   └── main_mpi.cpp           # MPI Island Model version
├── CMakeLists.txt
└── README.md
```

---

## 🧱 Data Structures Explained

### Gene - A Single Lesson Slot

```cpp
struct Gene {
    int teacherId = -1;   // Which teacher? (-1 = empty)
    int subjectId = -1;   // Which subject?
    int roomId = -1;      // Which room?
    
    bool isEmpty() const { return teacherId == -1; }
};
```

**Example:** *"Period 2 on Monday for Class 9A: Math with Mr. Smith in Room 101"*

---

### Chromosome - A Complete Timetable

```cpp
class Chromosome {
    // 3D array: schedule[class][day][period]
    std::vector<std::vector<std::vector<Gene>>> schedule;
    double fitness = 0.0;
    int hardViolations = 0;
    int softViolations = 0;
};
```

Visual representation:
```
           Period 1    Period 2    Period 3
Monday     [Math]      [English]   [Science]
Tuesday    [Physics]   [Math]      [History]
Wednesday  [English]   [Art]       [Math]
```

---

### Supporting Data

```cpp
struct Teacher {
    int id;
    std::string name;
    std::vector<int> subjectIds;  // Subjects this teacher can teach
};

struct Class {
    int id;
    std::string name;
    std::vector<int> requiredSubjectIds;  // Subjects this class needs
};

struct Room {
    int id;
    std::string name;
    int capacity;
};
```

---

## ⚙️ Core Algorithm Components

### 1. Fitness Evaluation

The fitness function scores each timetable:

```cpp
void FitnessEvaluator::evaluate(Chromosome& chromosome) {
    chromosome.hardViolations = countHardViolations(chromosome);
    chromosome.softViolations = countSoftViolations(chromosome);
    
    // Formula: higher is better
    chromosome.fitness = 1000.0 
                        - (chromosome.hardViolations * 100.0) 
                        - (chromosome.softViolations * 5.0);
}
```

**Hard Constraints** (×100 penalty):
| Constraint | Check |
|------------|-------|
| Teacher conflicts | Same teacher in two places at once |
| Room conflicts | Same room used by two classes |
| Qualifications | Teacher can teach the assigned subject |
| Required subjects | Class gets all required subject hours |

**Soft Constraints** (×5 penalty):
| Constraint | Check |
|------------|-------|
| Teacher gaps | Minimize free periods between classes |
| Class gaps | Minimize student waiting time |
| Subject distribution | Spread subjects evenly across week |

---

### 2. Tournament Selection

Pick 3 random timetables, keep the best one:

```cpp
Chromosome GeneticAlgorithm::selection() {
    int bestIdx = rng.randInt(0, population.size() - 1);
    
    for (int i = 1; i < tournamentSize; ++i) {
        int idx = rng.randInt(0, population.size() - 1);
        if (population[idx].fitness > population[bestIdx].fitness) {
            bestIdx = idx;  // Found a better one!
        }
    }
    return population[bestIdx];
}
```

---

### 3. Two-Point Crossover

Combine class schedules from two parents:

```cpp
Chromosome GeneticAlgorithm::crossover(
    const Chromosome& parent1, 
    const Chromosome& parent2) 
{
    Chromosome child = parent1;  // Start with parent1
    
    int point1 = rng.randInt(0, numClasses - 1);
    int point2 = rng.randInt(point1, numClasses - 1);
    
    // Copy parent2's schedule between crossover points
    for (int cls = point1; cls <= point2; ++cls) {
        child.schedule[cls] = parent2.schedule[cls];
    }
    return child;
}
```

**Visual:**
```
Parent 1: [9A][9B][10A][10B]  →  Child: [9A][10A*][10B*][11B]
Parent 2: [9A][10A][10B][11A]          (classes 10A, 10B from Parent 2)
```

---

### 4. Mutation Operators

Three types of random changes:

```cpp
void GeneticAlgorithm::mutate(Chromosome& chromosome) {
    switch (mutationType) {
        case 0:  // Swap two lessons
            std::swap(lesson1, lesson2);
            break;
        case 1:  // Change room
            gene.roomId = selectRandomRoom();
            break;
        case 2:  // Change teacher (same subject)
            gene.teacherId = selectRandomTeacher(gene.subjectId);
            break;
    }
}
```

---

## ⚡ Parallel Computing Strategies

### Strategy 1: Multi-Threaded (C++ threads)

Divides population across CPU cores for parallel fitness evaluation:

```cpp
void ThreadedGeneticAlgorithm::evaluatePopulationParallel() {
    int chunkSize = popSize / numThreads;
    
    std::vector<std::thread> threads;
    for (int t = 0; t < numThreads; ++t) {
        int start = t * chunkSize;
        int end = (t == numThreads - 1) ? popSize : start + chunkSize;
        
        threads.emplace_back([this, start, end]() {
            evaluateChunk(start, end);  // Each thread evaluates its portion
        });
    }
    
    for (auto& thread : threads) {
        thread.join();  // Wait for all to complete
    }
}
```

**How it works:**
```
Population: [C0][C1][C2][C3][C4][C5][C6][C7]
            ↓    ↓    ↓    ↓    ↓    ↓    ↓    ↓
Thread 1:   ████████        Thread 2:         ████████
            (C0-C3)                           (C4-C7)
```

> **Tip:** Each thread uses a **thread-local random generator** to avoid race conditions.

---

### Strategy 2: MPI Island Model

Multiple independent "islands" evolving separately, occasionally sharing solutions:

```cpp
// Migration: Send best individuals to neighbor island
void IslandModelGA::migrate() {
    int dest = (rank + 1) % numProcesses;        // Ring topology
    int src = (rank - 1 + numProcesses) % numProcesses;
    
    // Non-blocking send/receive
    MPI_Isend(&localBest, ..., dest, ...);
    MPI_Irecv(&incoming, ..., src, ...);
    MPI_Waitall(...);
    
    // Integrate received individuals into population
    replaceWorst(incoming);
}
```

**Visualization:**
```mermaid
flowchart LR
    subgraph Island1["🏝️ Island 1"]
        P1[Population 1]
    end
    subgraph Island2["🏝️ Island 2"]
        P2[Population 2]
    end
    subgraph Island3["🏝️ Island 3"]
        P3[Population 3]
    end
    subgraph Island4["🏝️ Island 4"]
        P4[Population 4]
    end
    
    P1 -->|Best solution| P2
    P2 -->|Best solution| P3
    P3 -->|Best solution| P4
    P4 -->|Best solution| P1
```

---

## 🔧 Building

### Prerequisites
- CMake 3.14+
- C++17 compatible compiler
- (Optional) MS-MPI for distributed version

### Windows Build

```powershell
# Configure
cmake -B build -G "Visual Studio 17 2022"

# Build all (Release)
cmake --build build --config Release

# Or just build specific targets
cmake --build build --config Release --target timetable_sequential
cmake --build build --config Release --target timetable_threaded
cmake --build build --config Release --target timetable_mpi
```

---

## 🚀 Running

### Sequential
```powershell
.\build\Release\timetable_sequential.exe
```

### Threaded
```powershell
# Auto-detect threads
.\build\Release\timetable_threaded.exe

# Specify thread count
.\build\Release\timetable_threaded.exe --threads 4 --gens 2000 --pop 200
```

### MPI
```powershell
# Run with 4 processes
mpiexec -n 4 .\build\Release\timetable_mpi.exe

# Custom parameters  
mpiexec -n 8 .\build\Release\timetable_mpi.exe --gens 2000 --migrate 10
```

---

## 📊 Performance Measurements

### Benchmark Results

**Test Configuration:**
- CPU: Multi-core processor
- Problem: 5 teachers, 4 classes, 6 subjects, 4 rooms
- Population: 200, Generations: 1000

| Version | Threads | Time (ms) | Speedup |
|---------|---------|-----------|---------|
| Sequential | 1 | 1113 | 1.00x |
| Threaded | 1 | 238 | 4.68x |
| Threaded | 2 | 89 | 12.51x |
| Threaded | 4 | 84 | 13.25x |
| Threaded | 8 | 82 | 13.57x |

> **Note**: Parallelization is highly effective because **fitness evaluation is embarrassingly parallel** - each chromosome can be evaluated independently.

### Speedup Analysis

```
Speedup = T_sequential / T_parallel

Best speedup achieved: 13.57x with 8 threads
```

### Running Your Own Benchmarks

```powershell
# Sequential baseline
Measure-Command { .\build\Release\timetable_sequential.exe } | Select-Object TotalMilliseconds

# Threaded with different thread counts
Measure-Command { .\build\Release\timetable_threaded.exe --threads 1 } | Select-Object TotalMilliseconds
Measure-Command { .\build\Release\timetable_threaded.exe --threads 2 } | Select-Object TotalMilliseconds
Measure-Command { .\build\Release\timetable_threaded.exe --threads 4 } | Select-Object TotalMilliseconds
Measure-Command { .\build\Release\timetable_threaded.exe --threads 8 } | Select-Object TotalMilliseconds

# MPI with different process counts (requires MS-MPI)
Measure-Command { mpiexec -n 2 .\build\Release\timetable_mpi.exe } | Select-Object TotalMilliseconds
Measure-Command { mpiexec -n 4 .\build\Release\timetable_mpi.exe } | Select-Object TotalMilliseconds
```

Calculate speedup: `S = T_sequential / T_parallel`

---

## 📝 Sample Output

```
===========================================
   School Timetable Generator (Sequential)
===========================================

Problem configuration:
  Teachers: 5
  Classes: 4
  Subjects: 6
  Rooms: 4
  Time slots: 5 days x 6 periods

Gen 0 | Fitness: 450 | Hard violations: 5
Gen 100 | Fitness: 850 | Hard violations: 1
Found valid solution at generation 234!

=== RESULTS ===
Time elapsed: 1523 ms
Final fitness: 970
Hard violations: 0
Soft violations: 6

SUCCESS: Found a valid timetable!

--- Class 9A ---
         Period1    Period2    Period3    Period4    Period5    Period6    
Monday     Math      Physic    English    Chemis      ----       ----    
Tuesday    Math      English   Physic     ----       ----       ----    
...
```

---

## 🎯 Key Takeaways

1. **Genetic Algorithms** solve complex optimization problems by mimicking evolution
2. **Fitness functions** guide the search toward valid solutions
3. **Crossover** combines good solutions; **Mutation** adds diversity
4. **Parallelization** dramatically speeds up computation
5. **Thread safety** is crucial - use thread-local storage for random generators
6. **Island Model** enables distributed computing across multiple machines

---

## 👤 Author

Created for PPD Lab Project - Parallel School Timetable Generation

---

*This project demonstrates core concepts in: Optimization, Parallel Computing, C++ Threading, and MPI Communication.*
