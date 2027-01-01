# The engine-agnostic core as a static library, for the builds outside Unreal: the tests and the SDL version.
# Defines the CarrotusCore target and, for the including project's own targets, CARROTUS_LANGUAGE_OPTIONS,
# CARROTUS_LANGUAGE_DEFINITIONS and CARROTUS_WARNINGS, which the project may have set itself.

set(CARROTUS_CORE_DIR "${CMAKE_CURRENT_LIST_DIR}")

# The same constraints as Unreal's build: no exceptions, no RTTI, and warnings are errors. Floating point is never
# contracted into fused multiply-adds, which would play a level otherwise from one processor to another (MSVC contracts
# nothing unless asked).
if(MSVC)
	# CMake adds /EHsc by default; drop it rather than overriding it per target.
	string(REGEX REPLACE "/EH[a-z]+" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
	set(CARROTUS_LANGUAGE_OPTIONS /EHs-c- /GR- /utf-8 /permissive-)
	set(CARROTUS_LANGUAGE_DEFINITIONS _HAS_EXCEPTIONS=0)
	set(CARROTUS_USUAL_WARNINGS /W4 /WX)
	# Visual Studio's own generator compiles a target's files one after another unless it is asked to share them out.
	if(CMAKE_GENERATOR MATCHES "Visual Studio")
		add_compile_options(/MP8)
	endif()
else()
	set(CARROTUS_LANGUAGE_OPTIONS -fno-exceptions -fno-rtti -ffp-contract=off)
	set(CARROTUS_LANGUAGE_DEFINITIONS "")
	# A field an aggregate's braces leave out has its default, which is what is meant.
	set(CARROTUS_USUAL_WARNINGS -Wall -Wextra -Wpedantic -Wno-missing-field-initializers -Werror)
endif()

if(NOT DEFINED CARROTUS_WARNINGS)
	set(CARROTUS_WARNINGS ${CARROTUS_USUAL_WARNINGS})
endif()

file(GLOB_RECURSE CARROTUS_CORE_SOURCES CONFIGURE_DEPENDS "${CARROTUS_CORE_DIR}/Private/*.cpp")
# Unreal's build puts all of a module's objects in one folder.
set(CARROTUS_CORE_NAMES "")
foreach(SOURCE ${CARROTUS_CORE_SOURCES})
	get_filename_component(NAME "${SOURCE}" NAME)
	string(TOLOWER "${NAME}" NAME)
	if(NAME IN_LIST CARROTUS_CORE_NAMES)
		message(FATAL_ERROR "Two of the core's source files are called ${NAME}")
	endif()
	list(APPEND CARROTUS_CORE_NAMES "${NAME}")
endforeach()
add_library(CarrotusCore STATIC ${CARROTUS_CORE_SOURCES})
# As in Unreal's build, the module's own sources also see its private headers.
target_include_directories(CarrotusCore PUBLIC "${CARROTUS_CORE_DIR}/Public" PRIVATE "${CARROTUS_CORE_DIR}/Private")
target_compile_options(CarrotusCore PUBLIC ${CARROTUS_LANGUAGE_OPTIONS} PRIVATE ${CARROTUS_WARNINGS})
# Unreal's build exports the core's API from its module; built on its own, the core exports nothing.
target_compile_definitions(CarrotusCore PUBLIC ${CARROTUS_LANGUAGE_DEFINITIONS} CARROTUSCORE_API=)
