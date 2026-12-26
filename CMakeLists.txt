cmake_minimum_required(VERSION 3.25)

project(number_recognition
    VERSION 0.10.0
    DESCRIPTION "A neural network for MNIST image recognition"
    LANGUAGES CXX
)

option(NUMREC_BUILD_GUI "Build the Qt application" ON)
option(NUMREC_BUILD_TESTS "Build the tests" ON)
option(NUMREC_COVERAGE "Measure the test coverage" OFF)
set(NUMREC_MODEL "" CACHE FILEPATH "Trained model to install, the window opens it at start")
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

# In Windows everything is in one folder that can be put anywhere
if(WIN32)
    enable_language(RC)
    set(CMAKE_INSTALL_BINDIR .)
    set(NUMREC_DATA_DIR .)
    set(NUMREC_DOC_DIR .)
else()
    set(NUMREC_DATA_DIR share/number_recognition)
    set(NUMREC_DOC_DIR share/doc/number-recognition)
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

install(DIRECTORY configs DESTINATION ${NUMREC_DATA_DIR})
if(NUMREC_MODEL)
    install(FILES ${NUMREC_MODEL} DESTINATION ${NUMREC_DATA_DIR} RENAME model.json)
endif()
if(WIN32)
    install(FILES LICENSE README.md DESTINATION ${NUMREC_DOC_DIR})
else()
    install(FILES LICENSE DESTINATION ${NUMREC_DOC_DIR} RENAME copyright)
endif()

# "cpack" makes a deb package
set(CPACK_GENERATOR DEB)
set(CPACK_PACKAGE_NAME number-recognition)
set(CPACK_PACKAGE_CONTACT "Vitalii Shkibtan <vetalguru@users.noreply.github.com>")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Neural network that recognizes handwritten digits")
set(CPACK_PACKAGE_DESCRIPTION
"The package has a window where you draw a digit and see the answer,
a command line program that trains the network, and a trained model.")
set(CPACK_PACKAGING_INSTALL_PREFIX /usr)
set(CPACK_STRIP_FILES ON)
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_SECTION science)
set(CPACK_DEBIAN_PACKAGE_HOMEPAGE https://github.com/vetalguru/number_recognition)
# Written by hand, because the systems name the packages of Qt differently and
# dpkg-shlibdeps knows only the names of the system it runs on
string(JOIN ", " CPACK_DEBIAN_PACKAGE_DEPENDS
    "libc6 (>= 2.38)"
    "libstdc++6 (>= 13.1)"
    "libqt6core6t64 (>= 6.4) | libqt6core6 (>= 6.4)"
    "libqt6gui6t64 (>= 6.4) | libqt6gui6 (>= 6.4)"
    "libqt6widgets6t64 (>= 6.4) | libqt6widgets6 (>= 6.4)"
)
# The rights of the directories must not depend on the umask of the build
set(CPACK_INSTALL_DEFAULT_DIRECTORY_PERMISSIONS
    OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
include(CPack)
