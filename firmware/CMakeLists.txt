cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME firmware)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# firmware라는 실행 파일(.elf)을 만들겠다고 선언 
# ${CMAKE_PROJECT_NAME}은 위쪽에서 정한 프로젝트 이름(firmware)로 변경됨
# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# firmware/cmake/CMakeLists.txt 파일을 읽어서 stm32cubemx 묶음 만들기
# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# console.h와 console.c를 만들고, CMake에게 헤더와 소스 파일을 알려주는 것 
# CMake는 파일을 찾아서 자동으로 컴파일 해주지 않음
# Add sources to executable - source 등록
# 실행 파일에 넣을 소스 파일 목록
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user sources here
    app/console/console.c # console.c를 컴파일해서 firmware.elf에 넣기 
    app/sched/sched.c
    app/tasks/tasks.c
    app/dem/dem.c
    app/sensor/sensor.c
    app/monitor/monitor.c
    app/warning/warning.c
)

# Add include paths - include 경로(header를 찾을 폴더 목록)
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined include paths
    app/console # compiler가 #include "console.h"를 만다면 이 폴더에서 찾아보라는 의미
    app/sched
    app/tasks
    app/dem
    app/sensor
    app/monitor
    app/warning
)

# compile 할 때 정의할 매크로
# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# CubeMX 묶음(HAL, Core 코드와 그 설정)을 실행 파일에 연결
# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)
