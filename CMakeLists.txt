cmake_minimum_required(VERSION 3.16)
project(ParcelService LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(parcels src/parcel.cpp src/registry.cpp src/storage.cpp)
target_include_directories(parcels PUBLIC src)
add_executable(parcel_service src/main.cpp)
target_link_libraries(parcel_service PRIVATE parcels)

include(CTest)
if(BUILD_TESTING)
    add_executable(parcel_tests tests/parcel_tests.cpp)
    target_link_libraries(parcel_tests PRIVATE parcels)
    add_test(NAME parcel_tests COMMAND parcel_tests)

    add_executable(storage_tests tests/storage_tests.cpp)
    target_link_libraries(storage_tests PRIVATE parcels)
    add_test(NAME storage_tests COMMAND storage_tests)

    add_test(NAME menu_session
        COMMAND "${CMAKE_COMMAND}" "-DPROGRAM=$<TARGET_FILE:parcel_service>"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/menu_session.cmake")
endif()
