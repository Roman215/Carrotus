# The SDL version: the games through SDL3's windows, input, audio and GPU API, beside the Unreal one, on the same
# engine-agnostic core.
cmake_minimum_required(VERSION 3.25)
project(CarrotusSdl LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The compiler's runtime goes into the program on Windows: nothing has to be installed for it, and its own library needs Windows 10.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
# Symbols for every build: they turn a player's crash report into source lines.
set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT ProgramDatabase)

set(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")
include("${REPO_ROOT}/Source/CarrotusCore/CarrotusCore.cmake")

set(SDLKIT_COMPILE_OPTIONS ${CARROTUS_LANGUAGE_OPTIONS} ${CARROTUS_WARNINGS})
set(SDLKIT_COMPILE_DEFINITIONS ${CARROTUS_LANGUAGE_DEFINITIONS})
set(SDLKIT_SHADER_FOLDERS "${REPO_ROOT}/Shaders/Private")
include("${CMAKE_CURRENT_SOURCE_DIR}/Kit/Kit.cmake")

file(GLOB_RECURSE FRONTEND_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Private/*.cpp")
list(REMOVE_ITEM FRONTEND_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/Private/Main.cpp")
add_library(CarrotusSdlFrontend STATIC ${FRONTEND_SOURCES})
target_include_directories(CarrotusSdlFrontend PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Private")
target_link_libraries(CarrotusSdlFrontend PUBLIC CarrotusCore SdlKit)
target_compile_options(CarrotusSdlFrontend PRIVATE ${CARROTUS_WARNINGS})

# The port's version, which every frontend shares.
set(PROJECT_SETTINGS "${REPO_ROOT}/Config/DefaultGame.ini")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${PROJECT_SETTINGS}")
file(STRINGS "${PROJECT_SETTINGS}" CARROTUS_VERSION REGEX "^ProjectVersion=")
string(REPLACE "ProjectVersion=" "" CARROTUS_VERSION "${CARROTUS_VERSION}")
target_compile_definitions(CarrotusSdlFrontend PUBLIC CARROTUS_VERSION="${CARROTUS_VERSION}")

if(LINUX)
	# The window's icon: Windows and macOS have it from the program's file.
	sdlkit_file(CarrotusSdlFrontend "${CMAKE_CURRENT_SOURCE_DIR}/Linux/Carrotus.png" WindowIcon)
endif()

# Everything that is drawn, and once more for the pictures a look is made from (FOR_LOOK).
set(SHADERS "${CMAKE_CURRENT_SOURCE_DIR}/Shaders")
foreach(SHADER FrameQuad FrameView FrameLook)
	sdlkit_shader(CarrotusSdlFrontend "${SHADERS}/${SHADER}.hlsl" MainVS vs)
endforeach()
foreach(LOOK "" FOR_LOOK)
	sdlkit_shader(CarrotusSdlFrontend "${SHADERS}/FrameQuad.hlsl" MainPS ps ${LOOK})
	sdlkit_shader(CarrotusSdlFrontend "${SHADERS}/FrameView.hlsl" FinishPS ps ${LOOK})
	foreach(BEHIND Ground Backdrop Floor)
		sdlkit_shader(CarrotusSdlFrontend "${SHADERS}/FrameBehind.hlsl" ${BEHIND}PS ps ${LOOK})
	endforeach()
endforeach()
foreach(BEHIND Ground Backdrop)
	sdlkit_shader(CarrotusSdlFrontend "${SHADERS}/FrameBehind.hlsl" ${BEHIND}PS ps FOR_LOOK FINELY)
endforeach()
sdlkit_shader(CarrotusSdlFrontend "${SHADERS}/FrameQuad.hlsl" BendPS ps)
foreach(STEP Smooth Shrink Spread Out)
	sdlkit_shader(CarrotusSdlFrontend "${SHADERS}/FrameLook.hlsl" ${STEP}PS ps)
endforeach()

sdlkit_shader(CarrotusSdlFrontend "${SHADERS}/TouchControl.hlsl" MainPS ps)

set(APPLE_FILES "${CMAKE_CURRENT_SOURCE_DIR}/Apple")

# The licenses of what is linked into the program.
set(NOTICES "Carrotus includes SDL (https://www.libsdl.org), under these licenses.\n")
foreach(LICENSE LICENSE.txt src/hidapi/LICENSE-bsd.txt src/video/yuv2rgb/LICENSE)
	file(READ "${SDL3_SOURCE_DIR}/${LICENSE}" LICENSE_TEXT)
	string(APPEND NOTICES "\n---- SDL: ${LICENSE}\n\n${LICENSE_TEXT}")
endforeach()
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/NOTICES.txt" CONTENT "${NOTICES}" @ONLY)

set(PROGRAM_FILES "${CMAKE_CURRENT_SOURCE_DIR}/Private/Main.cpp")
if(WIN32)
	# Its icon.
	enable_language(RC)
	list(APPEND PROGRAM_FILES "${CMAKE_CURRENT_SOURCE_DIR}/Windows/Carrotus.rc")
endif()
if(ANDROID)
	# The library its activity loads: SDL's name for it.
	add_library(CarrotusSdl SHARED ${PROGRAM_FILES})
	set_target_properties(CarrotusSdl PROPERTIES OUTPUT_NAME main)
else()
	add_executable(CarrotusSdl ${PROGRAM_FILES})
endif()
target_link_libraries(CarrotusSdl PRIVATE CarrotusSdlFrontend)
target_compile_options(CarrotusSdl PRIVATE $<$<COMPILE_LANGUAGE:CXX>:${CARROTUS_WARNINGS}>)
if(MSVC)
	# With symbols the linker keeps what nothing uses unless told, and names the builder's folders in the program.
	target_link_options(CarrotusSdl PRIVATE /DEBUG /OPT:REF /OPT:ICF /INCREMENTAL:NO /PDBALTPATH:%_PDB%)
	# Windows' newer dialogs, whose buttons are as wide as their words.
	target_link_options(CarrotusSdl PRIVATE
		"/MANIFESTDEPENDENCY:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'")
endif()
# A windowed program on Windows; an application bundle on macOS.
set_target_properties(CarrotusSdl PROPERTIES
	WIN32_EXECUTABLE TRUE
	MACOSX_BUNDLE TRUE
	MACOSX_BUNDLE_BUNDLE_NAME "Carrotus"
	MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.roman215.carrotus"
	MACOSX_BUNDLE_SHORT_VERSION_STRING "${CARROTUS_VERSION}"
	MACOSX_BUNDLE_BUNDLE_VERSION "${CARROTUS_VERSION}"
	MACOSX_BUNDLE_INFO_PLIST "${APPLE_FILES}/Info-macOS.plist")
# The notices beside the program, or in its bundle's resources with its icon.
set(BESIDE "$<TARGET_FILE_DIR:CarrotusSdl>")
set(BESIDE_FILES "${CMAKE_CURRENT_BINARY_DIR}/NOTICES.txt")
if(APPLE)
	set(BESIDE "$<TARGET_BUNDLE_CONTENT_DIR:CarrotusSdl>/Resources")
	list(APPEND BESIDE_FILES "${APPLE_FILES}/Carrotus.icns")
endif()
add_custom_command(TARGET CarrotusSdl POST_BUILD VERBATIM
	COMMAND "${CMAKE_COMMAND}" -E make_directory "${BESIDE}"
	COMMAND "${CMAKE_COMMAND}" -E copy_if_different ${BESIDE_FILES} "${BESIDE}")

# Draws the game into PNG files without a window, for checking the frontend's drawing (Tools/Render.cpp).
add_executable(CarrotusSdlRender "${CMAKE_CURRENT_SOURCE_DIR}/Tools/Render.cpp")
target_link_libraries(CarrotusSdlRender PRIVATE CarrotusSdlFrontend)
target_compile_options(CarrotusSdlRender PRIVATE ${CARROTUS_WARNINGS})

# The frontend's own logic, apart from the GPU and the devices.
set(CATCH2_DIR "${REPO_ROOT}/ThirdParty/Catch2")
add_library(Catch2 STATIC "${CATCH2_DIR}/catch_amalgamated.cpp")
target_include_directories(Catch2 SYSTEM PUBLIC "${CATCH2_DIR}")
target_compile_options(Catch2 PRIVATE ${CARROTUS_LANGUAGE_OPTIONS})
target_compile_definitions(Catch2 PRIVATE ${CARROTUS_LANGUAGE_DEFINITIONS})
file(GLOB TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Tests/*.cpp")
add_executable(CarrotusSdlTests ${TEST_SOURCES})
target_include_directories(CarrotusSdlTests PRIVATE "${REPO_ROOT}/Tests")
target_link_libraries(CarrotusSdlTests PRIVATE CarrotusSdlFrontend Catch2)
target_compile_options(CarrotusSdlTests PRIVATE ${CARROTUS_WARNINGS})
enable_testing()
include("${CATCH2_DIR}/Catch.cmake")
catch_discover_tests(CarrotusSdlTests DISCOVERY_MODE PRE_TEST)
