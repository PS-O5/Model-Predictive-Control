cmake_minimum_required(VERSION 3.14)
project(reaction_wheel_fgm CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Optimize for speed; we want to emulate the fast execution we'll need on the MCU
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -Wall -Wextra")

# Fetch Eigen3 automatically
#include(FetchContent)
#FetchContent_Declare(
#  Eigen3
#  GIT_REPOSITORY https://gitlab.com/libeigen/eigen.git
#  GIT_TAG        3.4.0
#)
#FetchContent_MakeAvailable(Eigen3)

# Locate system-installed Eigen3
find_package(Eigen3 REQUIRED NO_MODULE)

# Include directories
include_directories(include)

# The core MPC Solver Library (Ported to MCU later)
add_library(fgm_solver src/fgm_solver.cxx)
target_link_libraries(fgm_solver PUBLIC Eigen3::Eigen)

# The Phase 1 Simulation Harness (Runs on PC)
add_executable(sim_runner sim/main.cxx)
target_link_libraries(sim_runner PRIVATE fgm_solver)
