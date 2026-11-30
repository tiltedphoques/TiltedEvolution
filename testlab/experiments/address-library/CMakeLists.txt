cmake_minimum_required(VERSION 3.21)
project(everbound_address_library LANGUAGES CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8 OR NOT MSVC)
    message(FATAL_ERROR "This comparison requires x64 MSVC.")
endif()

set(CANDIDATE_INCLUDE "" CACHE PATH "Pinned CommonLibSSE include directory")
set(BINARY_IO_SOURCE "" CACHE PATH "Pinned binary_io source directory")
if(NOT EXISTS "${CANDIDATE_INCLUDE}/REL/AddressLibraryV5.h" OR
   NOT EXISTS "${BINARY_IO_SOURCE}/CMakeLists.txt")
    message(FATAL_ERROR "Provide the candidate and binary_io paths documented for EVB-ENG-05.")
endif()

set(BUILD_TESTING OFF CACHE BOOL "Build dependency tests" FORCE)
add_subdirectory("${BINARY_IO_SOURCE}" binary_io EXCLUDE_FROM_ALL)
add_executable(address_library_probe compare.cpp)
target_compile_features(address_library_probe PRIVATE cxx_std_20)
target_include_directories(address_library_probe PRIVATE "${CANDIDATE_INCLUDE}" "../../../Code/client")
target_link_libraries(address_library_probe PRIVATE binary_io::binary_io)

enable_testing()
add_test(NAME address_library_v5_preflight
    COMMAND address_library_probe --test-v5 "${CMAKE_CURRENT_BINARY_DIR}/fixtures/v5")
