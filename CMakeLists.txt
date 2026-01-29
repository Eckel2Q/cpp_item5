# CMakeLists.txt
cmake_minimum_required(VERSION 3.15)
project(GoldClicker)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Change this path if your Qt installation is in another directory
set(Qt6_DIR "C:/Qt/6.9.0/mingw_64/lib/cmake/Qt6")

find_package(Qt6 COMPONENTS Widgets REQUIRED)

add_executable(GoldClicker main.cpp)

target_include_directories(GoldClicker PRIVATE ${Qt6Widgets_INCLUDE_DIRS})
target_link_libraries(GoldClicker PRIVATE Qt6::Widgets)