cmake_minimum_required(VERSION 3.25)
project(timetable-engine VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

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

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_Declare(
	googletest
	GIT_REPOSITORY https://github.com/google/googletest.git
	GIT_TAG v1.17.0
)

FetchContent_MakeAvailable(googletest)

add_library(${PROJECT_NAME}_lib STATIC
	src/config.cpp
	src/engine.cpp
	src/logger.cpp
	src/model/builder.cpp
	src/model/constraints.cpp
	src/model/variables.cpp
	src/refactored/constraints.cpp
	src/refactored/model.cpp
	src/refactored/time.cpp
	src/refactored/filesystem.cpp
)

target_include_directories(${PROJECT_NAME}_lib PUBLIC include)

target_link_libraries(${PROJECT_NAME}_lib PUBLIC
	argparse::argparse
	highs::highs
	flatbuffers
	mio::mio
)

add_executable(${PROJECT_NAME} src/main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE ${PROJECT_NAME}_lib)

enable_testing()
include(GoogleTest)

add_subdirectory(tests)