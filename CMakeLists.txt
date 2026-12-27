cmake_minimum_required(VERSION 3.16)
project(Merge2048 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(PUZZLE2048_BUILD_GUI "Build the Cocos2d-x desktop game" ON)
option(PUZZLE2048_UI_FIXTURE "Build a GUI preview with a deterministic test fixture" OFF)

if(PUZZLE2048_UI_FIXTURE AND NOT PUZZLE2048_BUILD_GUI)
    message(FATAL_ERROR "PUZZLE2048_UI_FIXTURE requires PUZZLE2048_BUILD_GUI=ON.")
endif()

if(NOT PUZZLE2048_UI_FIXTURE)
    add_library(puzzle2048_rules STATIC
        Classes/rules/Board.cpp
        Classes/rules/Game.cpp
        Classes/rules/Hint.cpp
        Classes/rules/Storage.cpp
    )
    target_include_directories(puzzle2048_rules PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Classes")

    include(CTest)
    if(BUILD_TESTING)
        add_executable(rules_tests tests/rules_tests.cpp)
        target_link_libraries(rules_tests PRIVATE puzzle2048_rules)
        set(rules_test_data "${CMAKE_CURRENT_BINARY_DIR}/rules-test-data")
        file(MAKE_DIRECTORY "${rules_test_data}")
        add_test(NAME puzzle2048.rules COMMAND rules_tests .)
        set_tests_properties(puzzle2048.rules PROPERTIES WORKING_DIRECTORY "${rules_test_data}")
    endif()
endif()

if(NOT PUZZLE2048_BUILD_GUI)
    return()
endif()

if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "The GUI requires MSVC and the Win32 (x86) platform. Use -A Win32 with a Visual Studio generator.")
endif()

set(COCOS2DX_ROOT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cocos2d" CACHE PATH
    "Root of the Cocos2d-x 3.17.2 SDK and its bundled dependencies")
set(cocos_header "${COCOS2DX_ROOT_PATH}/cocos/cocos2d.h")
if(NOT EXISTS "${cocos_header}" OR
   NOT EXISTS "${COCOS2DX_ROOT_PATH}/external/CMakeLists.txt" OR
   NOT EXISTS "${COCOS2DX_ROOT_PATH}/cmake/Modules/CocosBuildSet.cmake")
    message(FATAL_ERROR "Set COCOS2DX_ROOT_PATH to a complete Cocos2d-x 3.17.2 SDK directory, including external dependencies.")
endif()

file(STRINGS "${cocos_header}" cocos_version
    REGEX "^#define[ \t]+COCOS2D_VERSION[ \t]+0x00031702[ \t]*$")
if(NOT cocos_version)
    message(FATAL_ERROR "Cocos2d-x 3.17.2 is required (COCOS2D_VERSION 0x00031702).")
endif()

# Use the engine's CMake modules to link its Win32 libraries and copy the DLLs.
list(PREPEND CMAKE_MODULE_PATH "${COCOS2DX_ROOT_PATH}/cmake/Modules")
set(BUILD_SHARED_LIBS OFF)
include(CocosBuildSet)
add_subdirectory("${COCOS2DX_ROOT_PATH}/cocos" "${ENGINE_BINARY_PATH}/cocos/core")

set(app_name Merge2048)
if(PUZZLE2048_UI_FIXTURE)
    set(app_name Merge2048Preview)
endif()

add_executable(${app_name} WIN32
    platform/win32/main.cpp
    Classes/AppDelegate.cpp
    Classes/ui/GameScene.cpp
    Classes/ui/GameView.cpp
    Classes/ui/Actions.cpp
    Classes/ui/PixelArt.cpp
)
target_include_directories(${app_name} PRIVATE Classes)
target_compile_definitions(${app_name} PRIVATE NOMINMAX)
target_link_libraries(${app_name} cocos2d)

if(PUZZLE2048_UI_FIXTURE)
    target_sources(${app_name} PRIVATE tests/ui_fixture/GameFixture.cpp)
else()
    target_link_libraries(${app_name} puzzle2048_rules)
endif()

target_compile_options(${app_name} PRIVATE /utf-8)
add_custom_command(TARGET ${app_name} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/Resources" "$<TARGET_FILE_DIR:${app_name}>/Resources"
    VERBATIM)

setup_cocos_app_config(${app_name})
cocos_copy_target_dll(${app_name})
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT ${app_name})
