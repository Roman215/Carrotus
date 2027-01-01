# Builds the engine-agnostic core as a static library and runs its tests with CTest.
cmake_minimum_required(VERSION 3.25)
project(CarrotusTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")
set(CORE_DIR "${REPO_ROOT}/Source/CarrotusCore")
set(CATCH2_DIR "${REPO_ROOT}/ThirdParty/Catch2")

option(CARROTUS_CHECK_ADDRESSES "Stop a test that reads or writes outside of what it allocated" OFF)
if(CARROTUS_CHECK_ADDRESSES)
	if(MSVC)
		add_compile_options(/fsanitize=address /Zi)
		# What to warn of is for the usual build to judge, which has none of the checker's additions.
		set(CARROTUS_WARNINGS /W4)
		# The compiler finds no way to optimize a coroutine of these with the checker in it (C4737), and refuses the files.
		set_source_files_properties("${CORE_DIR}/Private/Jazz1/Menus/DifficultyMenu.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/Support/Jazz1Menus.cpp"
			PROPERTIES COMPILE_OPTIONS /Od SKIP_PRECOMPILE_HEADERS ON)
		add_link_options(/INCREMENTAL:NO /DEBUG)
	else()
		add_compile_options(-fsanitize=address,undefined -g)
		add_link_options(-fsanitize=address,undefined)
	endif()
endif()

include("${CORE_DIR}/CarrotusCore.cmake")

add_library(Catch2 STATIC "${CATCH2_DIR}/catch_amalgamated.cpp")
target_include_directories(Catch2 SYSTEM PUBLIC "${CATCH2_DIR}")
target_compile_options(Catch2 PRIVATE ${CARROTUS_LANGUAGE_OPTIONS})
# Support/SkippedTests.cpp has what stands in for its exceptions.
target_compile_definitions(Catch2 PRIVATE ${CARROTUS_LANGUAGE_DEFINITIONS} CATCH_CONFIG_DISABLE_EXCEPTIONS_CUSTOM_HANDLER)
if(ANDROID)
	# It writes to the system's log too.
	target_link_libraries(Catch2 PUBLIC log)
endif()

file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/CarrotusCore/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/Support/*.cpp")
add_executable(CarrotusCoreTests ${TEST_SOURCES})
target_include_directories(CarrotusCoreTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(CarrotusCoreTests PRIVATE CarrotusCore Catch2)
target_compile_options(CarrotusCoreTests PRIVATE ${CARROTUS_WARNINGS})
# Named for a device the tests are built for but not on.
set(CARROTUS_GAMES "${REPO_ROOT}/Games" CACHE STRING "The folder the tests find the player's games in")
target_compile_definitions(CarrotusCoreTests PRIVATE CARROTUS_GAMES_DIR="${CARROTUS_GAMES}")
# Nearly every test includes this header, a third of what a test takes to compile: it is prepared once for all of them.
target_precompile_headers(CarrotusCoreTests PRIVATE <catch_amalgamated.hpp>)
if(CARROTUS_CHECK_ADDRESSES AND MSVC)
	get_filename_component(COMPILER_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
	add_custom_command(TARGET CarrotusCoreTests POST_BUILD COMMAND "${CMAKE_COMMAND}" -E copy_if_different
		"${COMPILER_DIR}/clang_rt.asan_dynamic-x86_64.dll" "$<TARGET_FILE_DIR:CarrotusCoreTests>")
endif()

enable_testing()
include("${CATCH2_DIR}/Catch.cmake")
catch_discover_tests(CarrotusCoreTests DISCOVERY_MODE PRE_TEST)
