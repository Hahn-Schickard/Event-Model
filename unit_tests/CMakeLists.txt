cmake_minimum_required(VERSION 3.6)

set(THIS Unit_Tests_Runner)

file(GLOB Event_Model_TestSuite "${CMAKE_CURRENT_LIST_DIR}/Event_Model_TestSuite/*")

find_package(GTest REQUIRED)

add_executable(${THIS})
target_sources(${THIS} PRIVATE 
                       "testRunner.cpp"
                       ${Event_Model_TestSuite}
)

target_link_libraries(${THIS} PUBLIC
                              GTest::GTest
                              Event_Model_Pattern
)

target_compile_definitions(${THIS} PUBLIC MULTITHREADED)

add_test(
    NAME ${THIS}
    COMMAND ${THIS}
)

set_target_properties(${THIS} PROPERTIES
                              CXX_STANDARD 17
)
