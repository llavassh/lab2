cmake_minimum_required(VERSION 3.21)
project(Lab2_Indexing LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(LAB2_BUILD_GUI "Build the Qt 6 Widgets interface" ON)

add_executable(lab2_cli console_main.cpp)
target_include_directories(lab2_cli PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(lab2_tests tests.cpp)
target_include_directories(lab2_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

enable_testing()
add_test(NAME Lab2_Core_Tests COMMAND lab2_tests)

if(LAB2_BUILD_GUI)
    # Use REQUIRED so CMake reports a clear Qt installation/configuration error
    # instead of silently omitting lab2_gui and failing later with an unknown target.
    find_package(Qt6 REQUIRED COMPONENTS Widgets)

    set(CMAKE_AUTOMOC ON)
    add_executable(lab2_gui
        main.cpp
        MainWindow.cpp
        MainWindow.hpp
    )
    target_include_directories(lab2_gui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(lab2_gui PRIVATE Qt6::Widgets)
endif()

if(MSVC)
    target_compile_options(lab2_cli PRIVATE /W4 /permissive-)
    target_compile_options(lab2_tests PRIVATE /W4 /permissive-)
    if(TARGET lab2_gui)
        target_compile_options(lab2_gui PRIVATE /W4 /permissive-)
    endif()
else()
    target_compile_options(lab2_cli PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(lab2_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(TARGET lab2_gui)
        target_compile_options(lab2_gui PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endif()
