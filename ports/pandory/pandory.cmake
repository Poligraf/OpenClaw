# Pandory DX build of OpenClaw. Included from the top-level CMakeLists.txt when -DPANDORY=ON.
# SDL2_mixer, SDL2_ttf and SDL2_gfx are built from source and linked into the game; SDL2 and
# SDL2_image are the device's own libraries. PANDORY_DEPS is prepared by ports/pandory/build.sh.
# With -DOPENCLAW_TEST=ON and no toolchain file it builds a PC test program.
enable_language(C)
option(OPENCLAW_TEST "PC build with scripted keys and a state probe (never for the device)" OFF)
set(PANDORY_SDK "/opt/pandorydx" CACHE PATH "pandorydx-toolchain checkout")
set(PANDORY_DEPS "" CACHE PATH "dependency sources (ports/pandory/build.sh)")
set(PANDORY_VERSION "dev" CACHE STRING "version shown in the log")
if(NOT EXISTS "${PANDORY_DEPS}/include/SDL2/SDL_mixer.h")
    message(FATAL_ERROR "PANDORY_DEPS is not prepared: use ports/pandory/build.sh")
endif()

# our SDL 2.0.7 headers must win over ThirdParty/SDL2 (newer, Windows)
include_directories(BEFORE "${PANDORY_DEPS}/include" "${PANDORY_DEPS}/include/SDL2" "${CMAKE_CURRENT_SOURCE_DIR}/ports/pandory")
target_compile_definitions(openclaw PRIVATE OPENCLAW_PANDORY PANDORY_VERSION="${PANDORY_VERSION}" _REENTRANT)
target_compile_options(openclaw PRIVATE -fsigned-char -include "${CMAKE_CURRENT_SOURCE_DIR}/ports/pandory/sdl207_compat.h")

if(CMAKE_CROSSCOMPILING)
    set(_L "${PANDORY_SDK}/libraries_from_pandoradx")
    add_library(SDL2 SHARED IMPORTED)
    set_target_properties(SDL2 PROPERTIES IMPORTED_LOCATION "${_L}/libSDL2-2.0.so.0")
    add_library(SDL2_image SHARED IMPORTED)
    set_target_properties(SDL2_image PROPERTIES IMPORTED_LOCATION "${_L}/libSDL2_image-2.0.so.0")
    set(_FREETYPE "${_L}/libfreetype.so.6")
    set_target_properties(openclaw PROPERTIES LINK_FLAGS
        "-Wl,-rpath-link,${_L} -Wl,--allow-shlib-undefined")
else()
    find_library(_SDL2 SDL2 REQUIRED)
    find_library(_SDL2_IMAGE SDL2_image REQUIRED)
    find_library(_FREETYPE freetype REQUIRED)
    add_library(SDL2 SHARED IMPORTED)
    set_target_properties(SDL2 PROPERTIES IMPORTED_LOCATION "${_SDL2}")
    add_library(SDL2_image SHARED IMPORTED)
    set_target_properties(SDL2_image PROPERTIES IMPORTED_LOCATION "${_SDL2_IMAGE}")
endif()

# SDL2_mixer 2.0.4: sound effects (WAV) only; the music is played by pandory.cpp
set(_M "${PANDORY_DEPS}/SDL_mixer")
file(GLOB _MIX "${_M}/*.c")
list(FILTER _MIX EXCLUDE REGEX "/(playmus|playwave)\\.c$")
add_library(SDL2_mixer STATIC ${_MIX})
target_compile_definitions(SDL2_mixer PRIVATE MUSIC_WAV)
target_link_libraries(SDL2_mixer SDL2 m dl)

add_library(SDL2_ttf STATIC "${PANDORY_DEPS}/SDL_ttf/SDL_ttf.c")
target_include_directories(SDL2_ttf PRIVATE "${PANDORY_DEPS}/freetype/include")
if(CMAKE_CROSSCOMPILING)  # SDL_ceilf is newer than the device's SDL 2.0.7
    target_compile_options(SDL2_ttf PRIVATE -DSDL_ceilf=ceilf -include math.h)
endif()
target_link_libraries(SDL2_ttf SDL2 "${_FREETYPE}" m)

set(_G "${PANDORY_DEPS}/SDL2_gfx")
add_library(SDL2_gfx STATIC "${_G}/SDL2_gfxPrimitives.c" "${_G}/SDL2_rotozoom.c"
    "${_G}/SDL2_framerate.c" "${_G}/SDL2_imageFilter.c")
target_link_libraries(SDL2_gfx SDL2 m)

target_sources(openclaw PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/ports/pandory/pandory.cpp")
if(OPENCLAW_TEST)
    target_compile_definitions(openclaw PRIVATE OPENCLAW_TEST)
endif()
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
set_target_properties(openclaw PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
