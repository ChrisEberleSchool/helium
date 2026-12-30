cmake_minimum_required(VERSION 3.28)

project(Helium VERSION 0.1.0 LANGUAGES CXX)

# ---- Edit these lists ------------------------------------------------------

# Every .cpp in src/core and src/features. Headers don't need listing.
set(HELIUM_SOURCES
    src/core/base/args.cpp
    src/core/base/errors.cpp
    src/core/base/file_descriptor.cpp
    src/core/base/log.cpp
    src/core/isolation/process.cpp
    src/features/version.cpp
    src/features/help.cpp
    src/features/run.cpp
)

# Every unit test, such as src/core/base/args.test.cpp
set(HELIUM_UNIT_TESTS
    src/core/base/args.test.cpp
    src/core/base/errors.test.cpp
    src/core/base/file_descriptor.test.cpp
    src/core/isolation/process.test.cpp
)

# Every Bats test, such as tests/run.bats
set(HELIUM_BATS_TESTS
    tests/run.bats
    tests/version.bats
    tests/help.bats
    tests/debug.bats
)

# ---- You rarely need to touch anything below -------------------------------

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)  # not used, and it confuses clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


option(HELIUM_SANITIZE "Build with AddressSanitizer and UBSan" OFF)

# All of Helium except main.cpp, so the tests can use the same code.
# Settings marked PUBLIC also apply to everything that links to it.
# The empty file lets it build before the first part is written.
file(CONFIGURE OUTPUT empty.cpp CONTENT "")
add_library(helium_lib STATIC ${HELIUM_SOURCES} ${CMAKE_BINARY_DIR}/empty.cpp)
target_include_directories(helium_lib PUBLIC src)
target_compile_options(helium_lib PUBLIC -Wall -Wextra -Wpedantic)
target_compile_definitions(helium_lib PRIVATE HELIUM_VERSION="${PROJECT_VERSION}")
if(HELIUM_SANITIZE)
    target_compile_options(helium_lib PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(helium_lib PUBLIC -fsanitize=address,undefined)
endif()

# The program itself.
add_executable(helium src/main.cpp)
target_link_libraries(helium PRIVATE helium_lib)

# Tests. Run them all with: ctest --preset debug
enable_testing()

add_test(NAME structure COMMAND bash ${CMAKE_SOURCE_DIR}/tests/structure.sh)

if(HELIUM_UNIT_TESTS)
    find_package(Catch2 3 REQUIRED)
    include(Catch)
    add_executable(helium_tests ${HELIUM_UNIT_TESTS})
    target_link_libraries(helium_tests PRIVATE helium_lib Catch2::Catch2WithMain)
    catch_discover_tests(helium_tests PROPERTIES TIMEOUT 60)
endif()

if(HELIUM_BATS_TESTS)
    find_program(BATS bats REQUIRED)
    foreach(file IN LISTS HELIUM_BATS_TESTS)
        add_test(NAME ${file} COMMAND ${BATS} ${CMAKE_SOURCE_DIR}/${file})
        set_tests_properties(${file} PROPERTIES
            ENVIRONMENT "HELIUM=$<TARGET_FILE:helium>"
            TIMEOUT 60
            RUN_SERIAL ON)
    endforeach()
endif()
