set(TARGET ${PROJECT_NAME}_Unit_Tests_Runner)

#@+ ====================== User TEST SUITE configuration ==========================
if(NOT MULTITHREADING)
    message(FATAL_ERROR 
        "Cmake MULTITHREADING option must be set to ON for unit testing to work"
    )
endif(NOT MULTITHREADING)

file(GLOB GENERAL_TESTS "${CMAKE_CURRENT_LIST_DIR}/General/*.cc")
# =======================================================================================
add_executable(${PROJECT_NAME}_Multi_Threaded_Tests)

target_sources(${PROJECT_NAME}_Multi_Threaded_Tests
    PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/testRunner.cpp
        ${GENERAL_TESTS}
)

target_link_libraries(${PROJECT_NAME}_Multi_Threaded_Tests
    PRIVATE
        GTest::gtest
        GTest::gmock
        ${PROJECT_NAME}_MT
        ${PROJECT_NAME}_ThreadPool
)

PRINT_TARGET_PROPERTIES(${PROJECT_NAME}_Multi_Threaded_Tests)

add_test(
    NAME ${PROJECT_NAME}_Multi_Threaded_Tests
    COMMAND ${PROJECT_NAME}_Multi_Threaded_Tests
)

IMPORT_TARGET_DLLS(${PROJECT_NAME}_Multi_Threaded_Tests)
# =======================================================================================
add_executable(${PROJECT_NAME}_Single_Threaded_Tests)

target_sources(${PROJECT_NAME}_Single_Threaded_Tests
    PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/testRunner.cpp
        ${GENERAL_TESTS}
)

target_link_libraries(${PROJECT_NAME}_Single_Threaded_Tests
    PRIVATE
        GTest::gtest
        GTest::gmock
        ${PROJECT_NAME}_ST
        ${PROJECT_NAME}_ThreadPool
)

PRINT_TARGET_PROPERTIES(${PROJECT_NAME}_Single_Threaded_Tests)

add_test(
    NAME ${PROJECT_NAME}_Single_Threaded_Tests
    COMMAND ${PROJECT_NAME}_Single_Threaded_Tests
)

IMPORT_TARGET_DLLS(${PROJECT_NAME}_Single_Threaded_Tests)
#@- ======================== END OF USER CONFIGURATION ============================
# Composite target that executes all tests via single command, used by CI/CD
add_executable(${TARGET})

target_sources(${TARGET}
    PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/compositeRunner.cpp
)

target_link_libraries(${TARGET} 
    PRIVATE 
        stdc++fs
)

PRINT_TARGET_PROPERTIES(${TARGET})
