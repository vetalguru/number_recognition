find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent)

set(CMAKE_AUTOMOC ON)

# Everything but main(), so that the tests can run it
add_library(${GUI_RECOGNITION_NAME}_app STATIC
    include/drawwidget.hpp
    include/mainwindow.hpp
    include/mnistlearningform.hpp
    src/drawwidget.cpp
    src/mainwindow.cpp
    src/mnistlearningform.cpp
)
target_include_directories(${GUI_RECOGNITION_NAME}_app
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
    PRIVATE ${VERSION_DIR}
)
target_link_libraries(${GUI_RECOGNITION_NAME}_app
    PUBLIC ${LIB_RECOGNITION_NAME} Qt6::Widgets
    PRIVATE Qt6::Concurrent
)

add_executable(${GUI_RECOGNITION_NAME} src/main.cpp)
target_link_libraries(${GUI_RECOGNITION_NAME} PRIVATE ${GUI_RECOGNITION_NAME}_app)

install(TARGETS ${GUI_RECOGNITION_NAME})
