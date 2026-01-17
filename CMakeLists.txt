cmake_minimum_required(VERSION 3.10)
project(Space_Invaders LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)

add_executable(space-invaders src/main.cpp)
# If you install/shared SFML libraries, you may remove or change static/shared settings in your environment
target_link_libraries(space-invaders PRIVATE sfml-graphics sfml-window sfml-system)