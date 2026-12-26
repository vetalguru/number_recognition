cmake_minimum_required(VERSION 3.25)

project(number_recognition
    VERSION 0.9.0
    DESCRIPTION "A neural network for MNIST image recognition"
    LANGUAGES CXX
)

option(NUMREC_BUILD_GUI "Build the Qt application" ON)
option(NUMREC_BUILD_TESTS "Build the tests" ON)
option(NUMREC_COVERAGE "Measure the test coverage" OFF)
set(NUMREC_SANITIZE "" CACHE STRING "Sanitizers, for example address,undefined or thread")

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
add_compile_options(-Wall -Wextra -Wpedantic)

if(NUMREC_SANITIZE)
    add_compile_options(-fsanitize=${NUMREC_SANITIZE} -fno-sanitize-recover=all -fno-omit-frame-pointer)
    add_link_options(-fsanitize=${NUMREC_SANITIZE})
endif()
if(NUMREC_COVERAGE)
    # The threads must not lose the counts of each other
    add_compile_options(--coverage -fprofile-update=atomic)
    add_link_options(--coverage)
endif()

set(LIB_RECOGNITION_NAME recognition)
set(CMD_RECOGNITION_NAME numrec)
set(GUI_RECOGNITION_NAME numrecognition)

# The version header is the same for both applications
execute_process(
    COMMAND git rev-parse --short HEAD
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    OUTPUT_VARIABLE VERSION_BUILD
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
)
if(NOT VERSION_BUILD)
    set(VERSION_BUILD "unknown")
endif()
set(VERSION_DIR ${CMAKE_BINARY_DIR}/version)
configure_file(version.h.in ${VERSION_DIR}/version.h @ONLY)

set(MNIST_ZIP ${CMAKE_SOURCE_DIR}/data/mnist/mnist_datasets_csv.zip)
set(MNIST_OUTPUT_DIR ${CMAKE_BINARY_DIR}/mnist)
if(NOT EXISTS ${MNIST_OUTPUT_DIR}/mnist_train.csv OR NOT EXISTS ${MNIST_OUTPUT_DIR}/mnist_test.csv)
    message(STATUS "Extracting MNIST dataset to ${MNIST_OUTPUT_DIR}")
    file(ARCHIVE_EXTRACT INPUT ${MNIST_ZIP} DESTINATION ${MNIST_OUTPUT_DIR})
endif()

add_subdirectory(thirdparty)
add_subdirectory(lib)
add_subdirectory(cmd)
if(NUMREC_BUILD_GUI)
    add_subdirectory(gui)
endif()
if(NUMREC_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
