cmake_minimum_required(VERSION 3.12) 

set(THIS Event_Model_Pattern)

list(APPEND THIS_INCLUDES_DIRS
            ${INCLUDES_DIR}
)

INCLUDE_DIRS_AND_FILES("${THIS_INCLUDES_DIRS}" THIS_INCLUDES)

add_library(${THIS} INTERFACE)                

if(MULTITHREADING)
    message(STATUS "Enabling multithread asnyc event source!")
    target_compile_definitions(${THIS} INTERFACE MULTITHREADED)
    target_link_libraries(${THIS} INTERFACE
                                  HaSLL::HaSLL
                                  Stoppable::Stoppable
                                  Threadsafe_Containers::Threadsafe_Containers
                                  Threads::Threads
    )
endif()

target_include_directories(${THIS} INTERFACE
                           $<BUILD_INTERFACE:${INCLUDES_DIR}>
                           $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
                           $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/${PROJECT_NAME}>
)

target_compile_features(${THIS} INTERFACE cxx_std_17)

install(
    TARGETS ${THIS}
    EXPORT ${PROJECT_NAME}Targets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

install(
    FILES ${THIS_INCLUDES}
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/${PROJECT_NAME}
)
