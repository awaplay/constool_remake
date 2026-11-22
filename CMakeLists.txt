cmake_minimum_required(VERSION 3.20)
project(constool VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# Static CRT so the demo runs on machines without the VC++ redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(NOT WIN32)
  message(FATAL_ERROR "constool targets Windows (conhost / Windows Terminal / GDI window backends)")
endif()

option(CONSTOOL_BUILD_DEMO "Build the constool demo executable" ON)
option(CONSTOOL_BUILD_TESTS "Build the constool unit tests" ON)

if(MSVC)
  add_compile_options(/utf-8 /W4 /permissive- /Zc:__cplusplus /Zc:preprocessor /EHsc /wd4100)
endif()
add_compile_definitions(UNICODE _UNICODE NOMINMAX _CRT_SECURE_NO_WARNINGS)

# ---------------------------------------------------------------- library
file(GLOB_RECURSE CONSTOOL_SOURCES CONFIGURE_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
file(GLOB_RECURSE CONSTOOL_HEADERS CONFIGURE_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/*.hpp)

add_library(constool STATIC ${CONSTOOL_SOURCES} ${CONSTOOL_HEADERS})
target_include_directories(constool
  PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}/include
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(constool PUBLIC user32 gdi32 imm32 setupapi advapi32 shell32 ole32 cfgmgr32)

# ---------------------------------------------------------------- demo
if(CONSTOOL_BUILD_DEMO)
  file(GLOB CONSTOOL_DEMO_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/demo/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/demo/*.hpp)
  add_executable(constool_demo ${CONSTOOL_DEMO_SOURCES}
    ${CMAKE_CURRENT_SOURCE_DIR}/demo/constool_demo.manifest)
  target_link_libraries(constool_demo PRIVATE constool iphlpapi psapi pdh)
endif()

# ---------------------------------------------------------------- tests
if(CONSTOOL_BUILD_TESTS)
  file(GLOB CONSTOOL_TEST_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp)
  if(CONSTOOL_TEST_SOURCES)
    add_executable(constool_tests ${CONSTOOL_TEST_SOURCES})
    target_link_libraries(constool_tests PRIVATE constool)
    target_include_directories(constool_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    enable_testing()
    add_test(NAME constool_tests COMMAND constool_tests)
  endif()
endif()
