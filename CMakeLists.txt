cmake_minimum_required(VERSION 3.20)
project(s2c C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# The disassembly this port is translated from. Its build produces the ROM
# image (the game's data) and the listing file that the label addresses are
# read from.
set(S2DISASM_DIR "${CMAKE_SOURCE_DIR}/../s2disasm" CACHE PATH "Path to a built s2disasm checkout")
if(NOT EXISTS "${S2DISASM_DIR}/s2.lst")
	message(FATAL_ERROR "${S2DISASM_DIR}/s2.lst not found. Build s2disasm first (build.bat there).")
endif()

find_package(Python3 REQUIRED COMPONENTS Interpreter)
# SDL2: its CMake package (vcpkg, most Linux distributions), or pkg-config.
find_package(SDL2 CONFIG QUIET)
if(NOT TARGET SDL2::SDL2)
	find_package(PkgConfig REQUIRED)
	pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
	add_library(SDL2::SDL2 ALIAS PkgConfig::SDL2)
endif()

file(GLOB CORE_SOURCES CONFIGURE_DEPENDS src/core/*.c)
file(GLOB GAME_SOURCES CONFIGURE_DEPENDS src/game/*.c)
file(GLOB ALL_HEADERS CONFIGURE_DEPENDS src/core/*.h src/game/*.h)

# s2_symbols.h: every label and constant of the disassembly as a C macro.
# It depends on the sources because routines that exist as C functions get
# their address under a different name (see tools/gen_symbols.py). The script
# leaves the file untouched when nothing changed.
set(SYMBOLS_HEADER "${CMAKE_BINARY_DIR}/generated/s2_symbols.h")
set(GENERATED_SOURCE "${CMAKE_BINARY_DIR}/generated/s2_generated.c")
add_custom_command(
	OUTPUT "${SYMBOLS_HEADER}" "${GENERATED_SOURCE}"
		"${CMAKE_BINARY_DIR}/generated/s2_protos.h" "${CMAKE_BINARY_DIR}/generated/s2_fixes.h"
	COMMAND Python3::Interpreter "${CMAKE_SOURCE_DIR}/tools/gen_symbols.py"
		"${S2DISASM_DIR}/s2.lst" "${CMAKE_SOURCE_DIR}/src" "${SYMBOLS_HEADER}"
	DEPENDS tools/gen_symbols.py "${S2DISASM_DIR}/s2.lst" ${CORE_SOURCES} ${GAME_SOURCES} ${ALL_HEADERS}
	COMMENT "Generating s2_symbols.h"
	VERBATIM)

add_executable(s2c
	${CORE_SOURCES}
	${GAME_SOURCES}
	src/platform/main_sdl.c
	"${GENERATED_SOURCE}"
	"${SYMBOLS_HEADER}")
target_include_directories(s2c PRIVATE "${CMAKE_BINARY_DIR}/generated" src/game src/core)
target_link_libraries(s2c PRIVATE SDL2::SDL2)

if(MSVC)
	# The translation narrows integers constantly and on purpose.
	target_compile_options(s2c PRIVATE /W3 /wd4244 /wd4267 /wd4146 /wd4245)
	target_compile_definitions(s2c PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
	# The translation keeps every disassembly label as a C label or comment,
	# and many locals exist only to mirror registers.
	target_compile_options(s2c PRIVATE -Wall -Wno-unused-label -Wno-unused-variable
		-Wno-unused-but-set-variable -Wno-unused-function -fno-strict-aliasing -fwrapv)
	target_link_libraries(s2c PRIVATE m)
endif()
