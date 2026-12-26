include(CheckCXXSourceCompiles)

find_package(Boost 1.74.0 REQUIRED COMPONENTS json)
find_package(Threads REQUIRED)

add_library(${LIB_RECOGNITION_NAME}
    src/activation.cpp
    src/augmentation.cpp
    src/config.cpp
    src/denselayer.cpp
    src/digitimage.cpp
    src/kernels.cpp
    src/loss.cpp
    src/mnistcsvdataset.cpp
    src/modelfile.cpp
    src/network.cpp
    src/threadpool.cpp
    src/trainer.cpp
)

# The sources include "include/<name>.hpp"
target_include_directories(${LIB_RECOGNITION_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(${LIB_RECOGNITION_NAME} PRIVATE Boost::json Threads::Threads)

# "#pragma omp simd" lets the compiler reorder sums, no OpenMP runtime is used
set(KERNEL_OPTIONS -fopenmp-simd)
if(NOT NUMREC_COVERAGE)
    list(APPEND KERNEL_OPTIONS -O3 -ffp-contract=fast)
endif()
set_property(SOURCE src/kernels.cpp APPEND PROPERTY COMPILE_OPTIONS ${KERNEL_OPTIONS})

# Build the inner loops for AVX2 too where the compiler and the system can
# choose a version of a function at start. Sanitizers don't support it.
check_cxx_source_compiles("
    __attribute__((target_clones(\"arch=x86-64-v3\", \"default\")))
    int twice(int value) { return 2 * value; }
    int main(int argc, char**) { return twice(argc); }
" NUMREC_HAS_TARGET_CLONES)
if(NUMREC_HAS_TARGET_CLONES AND NOT NUMREC_SANITIZE AND NOT NUMREC_COVERAGE)
    set_property(SOURCE src/kernels.cpp APPEND PROPERTY COMPILE_DEFINITIONS NUMREC_CPU_DISPATCH)
endif()
