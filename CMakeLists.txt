cmake_minimum_required(VERSION 3.14)
project(TimetableGA VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)

# Source files (common library)
set(COMMON_SOURCES
    src/Timetable.cpp
    src/FitnessEvaluator.cpp
    src/GeneticAlgorithm.cpp
)

# Find required packages
find_package(Threads REQUIRED)

# Optional: Find MPI
find_package(MPI)

# ============================================================================
# Sequential executable
# ============================================================================
add_executable(timetable_sequential
    ${COMMON_SOURCES}
    src/main_sequential.cpp
)
target_link_libraries(timetable_sequential PRIVATE Threads::Threads)

# ============================================================================
# Threaded executable
# ============================================================================
add_executable(timetable_threaded
    ${COMMON_SOURCES}
    src/ThreadedGA.cpp
    src/main_threaded.cpp
)
target_link_libraries(timetable_threaded PRIVATE Threads::Threads)

# ============================================================================
# MPI executable (only if MPI found)
# ============================================================================
if(MPI_FOUND)
    message(STATUS "MPI found: ${MPI_CXX_COMPILER}")
    
    add_executable(timetable_mpi
        ${COMMON_SOURCES}
        src/IslandModelGA.cpp
        src/main_mpi.cpp
    )
    target_include_directories(timetable_mpi PRIVATE ${MPI_CXX_INCLUDE_DIRS})
    target_link_libraries(timetable_mpi PRIVATE Threads::Threads ${MPI_CXX_LIBRARIES})
    target_compile_definitions(timetable_mpi PRIVATE ${MPI_CXX_COMPILE_DEFINITIONS})
    
    if(MPI_CXX_COMPILE_FLAGS)
        target_compile_options(timetable_mpi PRIVATE ${MPI_CXX_COMPILE_FLAGS})
    endif()
    if(MPI_CXX_LINK_FLAGS)
        set_target_properties(timetable_mpi PROPERTIES LINK_FLAGS ${MPI_CXX_LINK_FLAGS})
    endif()
else()
    message(WARNING "MPI not found. The timetable_mpi executable will not be built.")
    message(STATUS "To build MPI version, install MS-MPI and set MPI_ROOT environment variable.")
endif()

# ============================================================================
# Compiler warnings
# ============================================================================
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ============================================================================
# Output directories
# ============================================================================
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/bin)
