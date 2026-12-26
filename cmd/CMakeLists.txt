find_package(Boost 1.74.0 REQUIRED COMPONENTS program_options)

# Everything but main(), so that the tests can run it
add_library(${CMD_RECOGNITION_NAME}_app STATIC src/application.cpp)
target_include_directories(${CMD_RECOGNITION_NAME}_app
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
    PRIVATE ${VERSION_DIR}
)
target_link_libraries(${CMD_RECOGNITION_NAME}_app
    PUBLIC ${LIB_RECOGNITION_NAME}
    PRIVATE Boost::program_options logger
)
if(WIN32)
    # MinGW hides localtime_r() of the logger without it
    target_compile_definitions(${CMD_RECOGNITION_NAME}_app PRIVATE _POSIX_THREAD_SAFE_FUNCTIONS=200112L)
endif()

add_executable(${CMD_RECOGNITION_NAME} src/main.cpp)
if(WIN32)
    target_sources(${CMD_RECOGNITION_NAME} PRIVATE ${PROJECT_SOURCE_DIR}/packaging/numrec.rc)
endif()
target_link_libraries(${CMD_RECOGNITION_NAME} PRIVATE ${CMD_RECOGNITION_NAME}_app)

install(TARGETS ${CMD_RECOGNITION_NAME})
