cmake_minimum_required(VERSION 3.14)
project(omega1_engine CXX C ASM)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Core MPC Library Headers
include_directories(include)

# -----------------------------------------------------------------------------
# HOST BUILD: Phase 1 (PC Simulator)
# -----------------------------------------------------------------------------
if(NOT CMAKE_CROSSCOMPILING)
    message(STATUS "Build Target: Host PC (Phase 1 Simulator)")
    
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -Wall -Wextra")

    # Use system Eigen3 for fast local compilation
    find_package(Eigen3 REQUIRED NO_MODULE)

    add_library(fgm_solver src/fgm_solver.cxx)
    target_link_libraries(fgm_solver PUBLIC Eigen3::Eigen)

    add_executable(sim_runner sim/main.cxx)
    target_link_libraries(sim_runner PRIVATE fgm_solver)

# -----------------------------------------------------------------------------
# TARGET BUILD: Phase 2 & 3 (STM32H743 Bare Metal)
# -----------------------------------------------------------------------------
else()
    message(STATUS "Build Target: STM32H743 Cortex-M7 (Phase 2/3 Bare Metal)")
    
    # Safely fetch Eigen specifically for the ARM compiler sandbox
    #include(FetchContent)
    #FetchContent_Declare(
    # Eigen3
    # GIT_REPOSITORY https://gitlab.com/libeigen/eigen.git
    # GIT_TAG        3.4.0
    #)
    #FetchContent_MakeAvailable(Eigen3)

    # Enable Assembly for the startup file
    enable_language(ASM)


    
    add_executable(omega1.elf 
        src/main.cxx 
        src/fgm_solver.cxx
        src/startup_stm32h743xx.s
        src/syscalls.c
    )

    # Point directly to the local submodule
    target_include_directories(omega1.elf PRIVATE ${CMAKE_SOURCE_DIR}/lib/eigen)
    target_include_directories(omega1.elf PRIVATE ${CMAKE_SOURCE_DIR}/include)
    
    # Link the fetched Eigen headers to our bare-metal executable
    #target_link_libraries(omega1.elf PRIVATE Eigen3::Eigen)

    # Generate the Memory Map file to verify ITCM/DTCM Gate Conditions
    target_link_options(omega1.elf PRIVATE "-Wl,-Map=${CMAKE_BINARY_DIR}/omega1.map")
endif()
