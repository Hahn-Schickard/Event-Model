#@+ ====================== User TEST SUITE configuration ==========================
if(NOT MULTITHREADING)
    message(FATAL_ERROR 
        "Cmake MULTITHREADING option must be set to ON for unit testing to work"
    )
endif(NOT MULTITHREADING)

file(GLOB THREAD_POOL_TESTS "${CMAKE_CURRENT_LIST_DIR}/Thread_Pool/*.cc")
# =======================================================================================
add_executable(${PROJECT_NAME}_Thread_Poll_Tests)

target_sources(${PROJECT_NAME}_Thread_Poll_Tests
    PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/testRunner.cpp
        ${THREAD_POOL_TESTS}
)

target_link_libraries(${PROJECT_NAME}_Thread_Poll_Tests
    PRIVATE
        GTest::gtest
        GTest::gmock
        ${PROJECT_NAME}_ThreadPool
)

PRINT_TARGET_PROPERTIES(${PROJECT_NAME}_Thread_Poll_Tests)

add_test(
    NAME ${PROJECT_NAME}_Thread_Poll_Tests
    COMMAND ${PROJECT_NAME}_Thread_Poll_Tests
)

IMPORT_TARGET_DLLS(${PROJECT_NAME}_Thread_Poll_Tests)
# =======================================================================================

file(GLOB EVENT_MODEL_TESTS "${CMAKE_CURRENT_LIST_DIR}/Event_Model/*.cc")
# =======================================================================================
add_executable(${PROJECT_NAME}_Single_Threaded_Tests)

target_sources(${PROJECT_NAME}_Single_Threaded_Tests
    PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/testRunner.cpp
        ${EVENT_MODEL_TESTS}
)

target_link_libraries(${PROJECT_NAME}_Single_Threaded_Tests
    PRIVATE
        GTest::gtest
        GTest::gmock
        ${PROJECT_NAME}_ST
)

PRINT_TARGET_PROPERTIES(${PROJECT_NAME}_Single_Threaded_Tests)

add_test(
    NAME ${PROJECT_NAME}_Single_Threaded_Tests
    COMMAND ${PROJECT_NAME}_Single_Threaded_Tests
)

IMPORT_TARGET_DLLS(${PROJECT_NAME}_Single_Threaded_Tests)
# =======================================================================================
add_executable(${PROJECT_NAME}_Multi_Threaded_Tests)

target_sources(${PROJECT_NAME}_Multi_Threaded_Tests
    PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/testRunner.cpp
        ${EVENT_MODEL_TESTS}
)

target_link_libraries(${PROJECT_NAME}_Multi_Threaded_Tests
    PRIVATE
        GTest::gtest
        GTest::gmock
        ${PROJECT_NAME}_MT
)

target_compile_definitions(${PROJECT_NAME}_Multi_Threaded_Tests 
        PUBLIC 
            __TESTING_EVENT_MODEL_MULTITHREADED_CAPABILITIES_A0DC
    )

PRINT_TARGET_PROPERTIES(${PROJECT_NAME}_Multi_Threaded_Tests)

add_test(
    NAME ${PROJECT_NAME}_Multi_Threaded_Tests
    COMMAND ${PROJECT_NAME}_Multi_Threaded_Tests
)

IMPORT_TARGET_DLLS(${PROJECT_NAME}_Multi_Threaded_Tests)
#@- ======================== END OF USER CONFIGURATION ============================
