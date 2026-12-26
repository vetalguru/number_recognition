include(FetchContent)

set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

# The GoogleTest of the system is used if there is one
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.15.2
    FIND_PACKAGE_ARGS NAMES GTest
)
FetchContent_MakeAvailable(googletest)

# Adds the test <name> from <name>.cpp linked with the given libraries
function(add_unit_test name)
    add_executable(${name} ${name}.cpp)
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(${name} PRIVATE ${ARGN})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES TIMEOUT 300)
endfunction()

add_unit_test(test_activation GTest::gtest_main ${LIB_RECOGNITION_NAME})
add_unit_test(test_augmentation GTest::gtest_main ${LIB_RECOGNITION_NAME})
add_unit_test(test_config GTest::gtest_main ${LIB_RECOGNITION_NAME})
target_compile_definitions(test_config PRIVATE CONFIG_DIR="${CMAKE_SOURCE_DIR}/configs")
add_unit_test(test_digit_image GTest::gtest_main ${LIB_RECOGNITION_NAME})
add_unit_test(test_kernels GTest::gtest_main ${LIB_RECOGNITION_NAME})
add_unit_test(test_mnist_csv_dataset GTest::gtest_main ${LIB_RECOGNITION_NAME})
add_unit_test(test_model_file GTest::gtest_main ${LIB_RECOGNITION_NAME})
add_unit_test(test_network GTest::gtest_main ${LIB_RECOGNITION_NAME})
add_unit_test(test_thread_pool GTest::gtest_main ${LIB_RECOGNITION_NAME})
add_unit_test(test_trainer GTest::gtest_main ${LIB_RECOGNITION_NAME})
add_unit_test(test_application GTest::gtest_main ${CMD_RECOGNITION_NAME}_app)

# Trains on a part of the real MNIST data
add_unit_test(test_mnist_training GTest::gtest_main ${LIB_RECOGNITION_NAME})
target_compile_definitions(test_mnist_training PRIVATE MNIST_DIR="${MNIST_OUTPUT_DIR}")
# Sanitizers make it a hundred times slower
set_tests_properties(test_mnist_training PROPERTIES TIMEOUT 900)

if(NUMREC_BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_unit_test(test_gui GTest::gtest ${GUI_RECOGNITION_NAME}_app Qt6::Test)
    set_tests_properties(test_gui PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
