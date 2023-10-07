cmake_minimum_required (VERSION 3.0)
cmake_policy(VERSION 3.0)
cmake_policy(SET CMP0092 NEW)
project(eww_utils)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin")

IF(NOT CMAKE_BUILD_TYPE)
    SET(CMAKE_BUILD_TYPE Debug CACHE STRING "Choose the type of build (Debug or Release)" FORCE)
ENDIF(NOT CMAKE_BUILD_TYPE)

add_subdirectory(lib)

function(make_target target_name source_files)
    list(APPEND SOURCE_FILES
        ${CMAKE_SOURCE_DIR}/src/sock.cpp
    )
    foreach(STRING ${source_files})
        list(APPEND SOURCE_FILES
            ${CMAKE_SOURCE_DIR}/src/${STRING}
        )
    endforeach()

    list(APPEND LIBS
        fmt
        nlohmann_json::nlohmann_json
    )

    add_executable(${target_name} ${SOURCE_FILES})
    target_link_libraries(${target_name} ${LIBS})
    target_compile_definitions(
        ${target_name} PUBLIC FMT_EXCEPTIONS=0 _CRT_SECURE_NO_WARNINGS
    )
    target_include_directories(${target_name} PRIVATE ./include)

    if(CMAKE_BUILD_TYPE MATCHES Debug)
        target_compile_definitions(${target_name} PUBLIC DEBUG=true)
    else()
        target_compile_definitions(${target_name} PUBLIC DEBUG=false)
    endif()

    target_compile_options(${target_name} PUBLIC
        -std=c++20 -Wall -Wunused -mavx2 -Werror
        -Wno-format -Wno-switch
        -Wno-deprecated-declarations -march=native
        $<$<CONFIG:Release>:-O3 -finline-functions -mtune=native>
    )
endfunction()

make_target(workspace_watcher workspace.cpp)

make_target(title_watcher title.cpp)

