cmake_minimum_required(VERSION 3.28)

project(RouteReadyCore LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# WARNING_CFLAGS and GCC_TREAT_WARNINGS_AS_ERRORS from the Xcode project.
set(ROUTEREADY_WARNINGS
  -Wall
  -Wextra
  -Wconversion
  -Wshadow
  -Wnon-virtual-dtor
  -Wno-unused-parameter
  -Werror
)

option(ROUTEREADY_SANITIZE "Build with the address and undefined-behavior sanitizers" OFF)
if(ROUTEREADY_SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

include(FetchContent)
if(ROUTEREADY_SANITIZE)
  # An installed GoogleTest was built without the sanitizers; mixing it with sanitized test code reports false container overflows in libc++.
  set(FETCHCONTENT_TRY_FIND_PACKAGE_MODE NEVER)
endif()
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG 063de7e9578f82b369302001269680b4b1553359
  FIND_PACKAGE_ARGS 1.18.0 NAMES GTest
)
FetchContent_MakeAvailable(googletest)

file(GLOB_RECURSE ROUTEREADY_CORE_SOURCES CONFIGURE_DEPENDS Core/src/*.cpp)
add_library(RouteReadyCore STATIC ${ROUTEREADY_CORE_SOURCES})
target_include_directories(RouteReadyCore
  PUBLIC Core/include
  PRIVATE Core/src ThirdParty
)
target_compile_features(RouteReadyCore PUBLIC cxx_std_23)
target_compile_options(RouteReadyCore PRIVATE ${ROUTEREADY_WARNINGS})

file(GLOB_RECURSE ROUTEREADY_CORE_TEST_SOURCES CONFIGURE_DEPENDS Core/tests/*.cpp)
add_executable(RouteReadyCoreTests ${ROUTEREADY_CORE_TEST_SOURCES})
target_include_directories(RouteReadyCoreTests PRIVATE Core/src Core/tests)
target_compile_options(RouteReadyCoreTests PRIVATE ${ROUTEREADY_WARNINGS})
target_compile_definitions(RouteReadyCoreTests PRIVATE ROUTEREADY_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(RouteReadyCoreTests PRIVATE RouteReadyCore GTest::gtest_main)

enable_testing()
include(GoogleTest)
gtest_discover_tests(RouteReadyCoreTests)
