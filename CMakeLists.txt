cmake_minimum_required(VERSION 3.20)
project(dodgem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(DODGEM_BUILD_GUI "Build the SFML front-end (needs SFML 2.6)" ON)

# Game logic: no graphics dependency.
add_library(dodgem_core STATIC src/dodgem.cpp)
target_include_directories(dodgem_core PUBLIC src)
if(MSVC)
  target_compile_options(dodgem_core PRIVATE /W4 /permissive-)
else()
  target_compile_options(dodgem_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_executable(dodgem_tests tests/test_dodgem.cpp)
target_link_libraries(dodgem_tests PRIVATE dodgem_core)
add_test(NAME dodgem_tests COMMAND dodgem_tests)

if(DODGEM_BUILD_GUI)
  # Use an installed SFML 2.6 if available, otherwise fetch and build it.
  # Set -DSFML_STATIC_LIBRARIES=ON to link a static SFML build.
  find_package(SFML 2.6 COMPONENTS graphics window system QUIET)
  if(NOT SFML_FOUND)
    include(FetchContent)
    FetchContent_Declare(SFML
      GIT_REPOSITORY https://github.com/SFML/SFML.git
      GIT_TAG 2.6.2
      GIT_SHALLOW ON)
    set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(SFML)
  endif()
  add_executable(dodgem src/main.cpp)
  target_link_libraries(dodgem PRIVATE dodgem_core sfml-graphics sfml-window sfml-system)
endif()
