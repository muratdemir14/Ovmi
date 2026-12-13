cmake_minimum_required(VERSION 3.16)
project(Ovmi VERSION 0.3.0 LANGUAGES CXX)

option(OVMI_BUILD_TESTS "Build Ovmi tests" ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(ovmi_core
    src/core/machine.cpp
    src/cpu/cpu.cpp
    src/cpu/real_mode_cpu.cpp
    src/memory/memory.cpp
    src/storage/disk_image.cpp
    src/devices/port_bus.cpp
    src/devices/vga_text.cpp
    src/firmware/boot_sector.cpp
)
target_include_directories(ovmi_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(ovmi src/main.cpp)
target_link_libraries(ovmi PRIVATE ovmi_core)

if(MSVC)
    target_compile_options(ovmi_core PRIVATE /W4 /permissive-)
    target_compile_options(ovmi PRIVATE /W4 /permissive-)
else()
    target_compile_options(ovmi_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(ovmi PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(OVMI_BUILD_TESTS)
    enable_testing()
    add_executable(ovmi_tests
        tests/test_main.cpp
        tests/test_cpu.cpp
        tests/test_real_mode_cpu.cpp
        tests/test_ia32_registers.cpp
        tests/test_ia32_execution_core.cpp
        tests/test_ia32_paging.cpp
        tests/test_memory.cpp
        tests/test_devices.cpp
        tests/test_storage.cpp
        tests/test_boot.cpp
    )
    target_link_libraries(ovmi_tests PRIVATE ovmi_core)
    add_test(NAME ovmi_tests COMMAND ovmi_tests)
endif()
