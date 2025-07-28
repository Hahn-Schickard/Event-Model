set(TARGET ${PROJECT_NAME})

#@+ =========================== User TARGET configuration ===============================
set(THIS_INCLUDES_DIR ${INCLUDES_DIR}/Event_Model)
file(GLOB THIS_INCLUDES ${THIS_INCLUDES_DIR}/*.hpp)
file(GLOB THIS_MT_DETAIL_FILES ${THIS_INCLUDES_DIR}/details/AsyncListener.hpp)
file(GLOB THIS_ST_DETAIL_FILES ${THIS_INCLUDES_DIR}/details/SimpleListener.hpp)

if(NOT MULTITHREADING AND PRIORITY_LISTENERS)
    message(FATAL_ERROR 
        "Can not create Single-threaded target with PRIORITY_LISTENERS option. "
        "PRIORITY_LISTENERS option can only be set for Multi-threaded target compilation. "
        "Please set MULTITHREADING option to ON, to use PRIORITY_LISTENERS option."
    )
endif(NOT MULTITHREADING AND PRIORITY_LISTENERS)

# =======================================================================================
add_library(${TARGET}_ST)

target_sources(${TARGET}_ST
    PUBLIC
        ${THIS_INCLUDES}
    PRIVATE
        ${THIS_ST_DETAIL_FILES}
        ${CMAKE_CURRENT_LIST_DIR}/Source.cpp
)

target_link_libraries(${TARGET}_ST
    PRIVATE
        Pal::Sigslot
)

target_include_directories(${TARGET}_ST
    PUBLIC
        $<BUILD_INTERFACE:${THIS_INCLUDES_DIR}>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/${PROJECT_NAME}>
)

target_compile_features(${TARGET}_ST INTERFACE cxx_std_17)

PRINT_TARGET_PROPERTIES(${TARGET}_ST)
# =======================================================================================
if(MULTITHREADING)
    add_library(${TARGET}_MT)

    target_sources(${TARGET}_MT
        PUBLIC
            ${THIS_INCLUDES}
        PRIVATE
            ${THIS_MT_DETAIL_FILES}
            ${CMAKE_CURRENT_LIST_DIR}/Source.cpp
            ${CMAKE_CURRENT_LIST_DIR}/AsyncListener.cpp
    )

    target_link_libraries(${TARGET}_MT
        PUBLIC 
            ${PROJECT_NAME}_ThreadPool
        PRIVATE
            Pal::Sigslot
    )

    target_include_directories(${TARGET}_MT
        PUBLIC
            $<BUILD_INTERFACE:${THIS_INCLUDES_DIR}>
            $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
            $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/${PROJECT_NAME}>
    )

    target_compile_definitions(${TARGET}_MT
            PUBLIC 
                __EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
        )

    if(PRIORITY_LISTENERS)
        target_compile_definitions(${TARGET}_MT
            PUBLIC 
                __EVENT_MODEL_PRIORITY_QUEUE_CXX_17_7ADD
        )
    endif(PRIORITY_LISTENERS)

    target_compile_features(${TARGET}_MT INTERFACE cxx_std_17)

    PRINT_TARGET_PROPERTIES(${TARGET}_MT)
endif(MULTITHREADING)

#@- =========================== END OF USER CONFIGURATION ===============================

INSTALL_HEADERS(HEADERS "${THIS_INCLUDES}")

#@+ =========================== User INSTALL configuration ==============================
if(MULTITHREADING)
    add_library(${PROJECT_NAME} ALIAS ${TARGET}_MT)

    INSTALL_TARGET(${TARGET}_MT)

    INSTALL_HEADERS(HEADERS "${THIS_MT_DETAIL_FILES}" DESTINATION details)
else()
    add_library(${PROJECT_NAME} ALIAS ${TARGET}_ST)

    INSTALL_TARGET(${TARGET}_ST)

    INSTALL_HEADERS(HEADERS "${THIS_ST_DETAIL_FILES}" DESTINATION details)
endif(MULTITHREADING)
#@- =========================== END OF USER CONFIGURATION ===============================
