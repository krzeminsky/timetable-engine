cmake_minimum_required(VERSION 3.14)
project(timetable-engine VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(${PROJECT_NAME} src/main.cpp src/config.cpp src/logger.cpp src/engine.cpp
	src/model/model_variables.cpp src/model/model_processing.cpp src/model/constraints.cpp
	src/model/variables.cpp)
target_include_directories(${PROJECT_NAME} PRIVATE include)

include(FetchContent)

FetchContent_Declare(
	argparse
	GIT_REPOSITORY https://github.com/p-ranav/argparse.git
	GIT_TAG v3.1
)
FetchContent_MakeAvailable(argparse)

set(FAST_BUILD ON CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
	highs
	GIT_REPOSITORY https://github.com/ERGO-Code/HiGHS.git
	GIT_TAG v1.7.0
)
FetchContent_MakeAvailable(highs)

set(FLATBUFFERS_BUILD_TESTS OFF CACHE INTERNAL "")
set(FLATBUFFERS_INSTALL OFF CACHE INTERNAL "")
FetchContent_Declare(
	flatbuffers
	GIT_REPOSITORY https://github.com/google/flatbuffers.git
	GIT_TAG v25.12.19
)
FetchContent_MakeAvailable(flatbuffers)

FetchContent_Declare(
	mio
	GIT_REPOSITORY https://github.com/mandreyel/mio.git
	GIT_TAG master
)

FetchContent_MakeAvailable(mio)

target_link_libraries(${PROJECT_NAME} PRIVATE
	argparse::argparse
	highs::highs
	flatbuffers
	mio::mio
)