cmake_minimum_required(VERSION 3.21)

project(flamec VERSION 0.1.0 LANGUAGES C)

add_subdirectory(src/external)
set(FLAME_DEBUG FALSE CACHE BOOL "Enable debug logging")

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(flameheaders INTERFACE)
target_include_directories(flameheaders INTERFACE ${PROJECT_SOURCE_DIR}/include)

add_library(flameutil
    src/error.c
    src/option.c)
target_link_libraries(flameutil PRIVATE flameheaders)

add_library(flamelexer src/lexer.c)
target_link_libraries(flamelexer PRIVATE flameheaders flameutil)

add_library(flameparser src/parser.c)
target_link_libraries(flameparser PRIVATE flameheaders flamelexer flameutil)

add_executable(${PROJECT_NAME} src/main.c)
target_link_libraries(${PROJECT_NAME} PRIVATE flameheaders flamelexer flameparser flameutil cpputils)
if (FLAME_DEBUG)
    add_compile_definitions(DEBUG)
endif()
