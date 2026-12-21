cmake_minimum_required(VERSION 3.20)
project(Custom_6_bit_image_format)

set(CMAKE_CXX_STANDARD 17)

find_package(SDL2 REQUIRED)

add_executable(Custom_6_bit_image_format
        main.cpp
        Kwantyzacja.cpp
        Kwantyzacja.h
        Pliki.cpp
        Pliki.h
)

target_include_directories(Custom_6_bit_image_format PRIVATE ${SDL2_INCLUDE_DIRS})
target_link_libraries(Custom_6_bit_image_format PRIVATE ${SDL2_LIBRARIES})
