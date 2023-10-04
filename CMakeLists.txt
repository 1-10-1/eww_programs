cmake_minimum_required (VERSION 3.0)
cmake_policy(VERSION 3.0)
cmake_policy(SET CMP0092 NEW)
project(hypr_workspace)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin")

IF(NOT CMAKE_BUILD_TYPE)
    SET(CMAKE_BUILD_TYPE Debug CACHE STRING "Choose the type of build (Debug or Release)" FORCE)
ENDIF(NOT CMAKE_BUILD_TYPE)

add_subdirectory(lib)

list(APPEND SOURCE_FILES
    ${CMAKE_SOURCE_DIR}/src/main.cpp
    ${CMAKE_SOURCE_DIR}/src/timer.cpp
)

list(APPEND LIBS
    fmt
)

add_executable(${PROJECT_NAME} ${SOURCE_FILES})
target_link_libraries(${PROJECT_NAME} ${LIBS})
target_compile_definitions(
    ${PROJECT_NAME} PUBLIC
    FMT_EXCEPTIONS=0 _CRT_SECURE_NO_WARNINGS
    MAGIC_ENUM_RANGE_MIN=-1 MAGIC_ENUM_RANGE_MAX=1000
)
target_include_directories(${PROJECT_NAME} PRIVATE ./include)

if(CMAKE_BUILD_TYPE MATCHES Debug)
    target_compile_definitions(${PROJECT_NAME} PUBLIC DEBUG=true)
else()
    target_compile_definitions(${PROJECT_NAME} PUBLIC DEBUG=false)
endif()

target_compile_options(${PROJECT_NAME} PUBLIC
    -std=c++2b -Wall -Wunused -mavx2 -Werror
    -Wno-format -Wno-switch
    -Wno-deprecated-declarations -march=native
    $<$<CONFIG:Release>:-O3 -finline-functions -mtune=native -flto>
)
