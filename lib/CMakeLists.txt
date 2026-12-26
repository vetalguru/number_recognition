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

# Build the inner loops for AVX2 too, the program chooses at start. The builds
# with sanitizers and coverage check the loops for any CPU.
if(NOT NUMREC_SANITIZE AND NOT NUMREC_COVERAGE)
    set_property(SOURCE src/kernels.cpp APPEND PROPERTY COMPILE_DEFINITIONS NUMREC_CPU_DISPATCH)
endif()
