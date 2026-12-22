cmake_minimum_required(VERSION 3.24)
project(InjectBhopInternal LANGUAGES C CXX)
if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "This project requires Windows and an MSVC-compatible x64 toolchain.")
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
add_library(Inject-Bhop-Internal SHARED
    project/dllmain.cpp
    project/bhop/runtime.cpp
    project/bhop/command.cpp
    project/platform/log.cpp
    project/game/access.cpp
    project/game/identity.cpp
    project/game/prediction.cpp
    project/game/serialization.cpp
    project/utilities/proto/proto.cpp
    project/utilities/hooking/impl/jmp.cpp
    project/utilities/hooking/impl/allocator.cpp
    project/external/zydis/zydis.c
)
target_include_directories(Inject-Bhop-Internal PRIVATE project)
target_compile_definitions(Inject-Bhop-Internal PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(Inject-Bhop-Internal PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4> $<$<COMPILE_LANGUAGE:CXX>:/EHsc>)
target_link_libraries(Inject-Bhop-Internal PRIVATE user32 bcrypt)
include(CTest)
if(BUILD_TESTING)
    add_executable(bhop-tests tests/main.cpp tests/landing_tests.cpp tests/command_tests.cpp project/utilities/proto/proto.cpp)
    target_include_directories(bhop-tests PRIVATE project)
    add_test(NAME bhop-tests COMMAND bhop-tests)
endif()
