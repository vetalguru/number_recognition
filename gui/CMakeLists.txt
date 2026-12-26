find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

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

add_executable(${GUI_RECOGNITION_NAME} src/main.cpp
    ${PROJECT_SOURCE_DIR}/packaging/numrecognition.qrc
)
if(WIN32)
    target_sources(${GUI_RECOGNITION_NAME} PRIVATE ${PROJECT_SOURCE_DIR}/packaging/numrecognition.rc)
    # Without a console window
    set_target_properties(${GUI_RECOGNITION_NAME} PROPERTIES WIN32_EXECUTABLE ON)
endif()
target_link_libraries(${GUI_RECOGNITION_NAME} PRIVATE ${GUI_RECOGNITION_NAME}_app)

install(TARGETS ${GUI_RECOGNITION_NAME})
if(NOT WIN32)
    install(FILES ${PROJECT_SOURCE_DIR}/packaging/numrecognition.desktop
        DESTINATION share/applications)
    install(FILES ${PROJECT_SOURCE_DIR}/packaging/numrecognition.png
        DESTINATION share/icons/hicolor/256x256/apps)
endif()
