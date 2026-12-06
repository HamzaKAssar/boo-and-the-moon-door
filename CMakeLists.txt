cmake_minimum_required(VERSION 3.24)
project(BooMoonDoor VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "Build raylib examples" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build static libraries" FORCE)
FetchContent_Declare(raylib
    URL https://codeload.github.com/raysan5/raylib/zip/refs/tags/5.5
    URL_HASH SHA256=00e8a7c85f7a5221e56ee8e4e1c6642b773eae73d29379a91c8ac5149e803f42
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE
)
FetchContent_MakeAvailable(raylib)

function(boo_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8 /wd4100)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_library(boo_core STATIC src/game.cpp src/levels.cpp)
target_include_directories(boo_core PUBLIC src)
boo_warnings(boo_core)

add_executable(boo_moon_door src/main.cpp src/audio.cpp src/storage.cpp src/render.cpp src/interface.cpp)
target_link_libraries(boo_moon_door PRIVATE boo_core raylib)
boo_warnings(boo_moon_door)
if(WIN32)
    set_target_properties(boo_moon_door PROPERTIES WIN32_EXECUTABLE TRUE)
    if(MSVC)
        target_link_options(boo_moon_door PRIVATE /ENTRY:mainCRTStartup)
    else()
        target_link_options(boo_moon_door PRIVATE -mwindows)
    endif()
endif()

add_custom_target(boo_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:boo_moon_door>/assets"
    VERBATIM
)
add_dependencies(boo_moon_door boo_assets)

include(CTest)
if(BUILD_TESTING)
    add_executable(boo_tests tests/game_tests.cpp)
    target_link_libraries(boo_tests PRIVATE boo_core)
    boo_warnings(boo_tests)
    add_test(NAME boo_campaign COMMAND boo_tests)
endif()

install(TARGETS boo_moon_door RUNTIME DESTINATION . COMPONENT BooGame)
install(DIRECTORY assets/ DESTINATION assets COMPONENT BooGame)
install(DIRECTORY licenses/ DESTINATION licenses COMPONENT BooGame)
install(DIRECTORY docs/ DESTINATION docs COMPONENT BooGame)
install(FILES README.md THIRD_PARTY_NOTICES.md DESTINATION . COMPONENT BooGame)
