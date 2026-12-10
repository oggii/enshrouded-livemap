cmake_minimum_required(VERSION 3.28)
project(enshrouded_livemap VERSION 1.10.2 LANGUAGES CXX ASM_MASM)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Static CRT: the Wine prefix of the server image needs no extra runtime.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
set(SAFETYHOOK_FETCH_ZYDIS ON CACHE BOOL "" FORCE)
FetchContent_Declare(
    safetyhook
    GIT_REPOSITORY https://github.com/cursey/safetyhook.git
    GIT_TAG v0.7.0
)
FetchContent_MakeAvailable(safetyhook)

add_library(livemap_core STATIC src/scan.cpp src/finds.cpp src/link.cpp src/text.cpp src/bases.cpp src/a2s.cpp src/discovered.cpp src/explored.cpp
    src/memory.cpp src/names.cpp src/deaths.cpp src/objects.cpp src/dungeon.cpp)
target_include_directories(livemap_core PUBLIC src)

# The DLL is named iphlpapi.dll because the server loads it in place of the real one.
add_library(iphlpapi SHARED
    src/main.cpp
    src/config.cpp
    src/log.cpp
    src/ecs.cpp
    src/scene.cpp
    src/world.cpp
    src/web.cpp
    src/announce.cpp
    src/public_ip.cpp
    src/proxy.cpp
    src/proxy_stubs.asm
    src/proxy.def
)
target_link_libraries(iphlpapi PRIVATE livemap_core safetyhook::safetyhook ws2_32 bcrypt winhttp)
target_compile_definitions(iphlpapi PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE _CRT_SECURE_NO_WARNINGS
    LIVEMAP_VERSION="${PROJECT_VERSION}")
target_compile_options(iphlpapi PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4 /permissive->)

# Offline check against an enshrouded_server.exe on disk: would the DLL hook this build?
add_executable(finds_test tests/finds_test.cpp)
target_link_libraries(finds_test PRIVATE livemap_core)
enable_testing()
add_test(NAME finds COMMAND finds_test)
add_executable(link_test tests/link_test.cpp)
target_link_libraries(link_test PRIVATE livemap_core)
add_test(NAME link COMMAND link_test)
add_executable(text_test tests/text_test.cpp)
target_link_libraries(text_test PRIVATE livemap_core)
add_test(NAME text COMMAND text_test)
add_executable(bases_test tests/bases_test.cpp)
target_link_libraries(bases_test PRIVATE livemap_core)
add_test(NAME bases COMMAND bases_test)
add_executable(a2s_test tests/a2s_test.cpp)
target_link_libraries(a2s_test PRIVATE livemap_core)
add_test(NAME a2s COMMAND a2s_test)
add_executable(discovered_test tests/discovered_test.cpp)
target_link_libraries(discovered_test PRIVATE livemap_core)
add_test(NAME discovered COMMAND discovered_test)
add_executable(explored_test tests/explored_test.cpp)
target_link_libraries(explored_test PRIVATE livemap_core)
add_test(NAME explored COMMAND explored_test)
add_executable(names_test tests/names_test.cpp)
target_link_libraries(names_test PRIVATE livemap_core)
add_test(NAME names COMMAND names_test)
add_executable(deaths_test tests/deaths_test.cpp)
target_link_libraries(deaths_test PRIVATE livemap_core)
add_test(NAME deaths COMMAND deaths_test)
add_executable(dungeon_test tests/dungeon_test.cpp)
target_link_libraries(dungeon_test PRIVATE livemap_core)
add_test(NAME dungeon COMMAND dungeon_test)
add_executable(objects_test tests/objects_test.cpp)
target_link_libraries(objects_test PRIVATE livemap_core)
add_test(NAME objects COMMAND objects_test)

add_executable(livemap_selftest tools/selftest.cpp)
target_link_libraries(livemap_selftest PRIVATE livemap_core)
target_compile_definitions(livemap_selftest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
