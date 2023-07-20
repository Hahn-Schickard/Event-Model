cmake_minimum_required(VERSION 3.15)
project(PackageTest CXX)

find_package(Event_Model CONFIG REQUIRED)
find_package(Threads)

add_executable(example example.cpp)
target_link_libraries(example Event_Model::Event_Model Threads::Threads)
