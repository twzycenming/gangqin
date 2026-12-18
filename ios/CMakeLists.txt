cmake_minimum_required(VERSION 3.21)
project(gangqin LANGUAGES C CXX OBJC)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
  message(FATAL_ERROR "This project must be configured with -DCMAKE_SYSTEM_NAME=iOS")
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "15.0" CACHE STRING "Minimum iOS version" FORCE)
set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
get_filename_component(GANGQIN_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)

include(FetchContent)
set(FETCHCONTENT_QUIET OFF)

FetchContent_Declare(zlib GIT_REPOSITORY https://github.com/madler/zlib.git GIT_TAG v1.3.1 GIT_SHALLOW TRUE)
set(ZLIB_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(ZLIB_BUILD_TESTING OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(zlib)

FetchContent_Declare(freetype GIT_REPOSITORY https://github.com/freetype/freetype.git GIT_TAG VER-2-13-3 GIT_SHALLOW TRUE)
set(FT_DISABLE_HARFBUZZ ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BROTLI ON CACHE BOOL "" FORCE)
set(FT_DISABLE_PNG ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BZIP2 ON CACHE BOOL "" FORCE)
set(FT_DISABLE_ZLIB OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(freetype)

FetchContent_Declare(sdl2 GIT_REPOSITORY https://github.com/libsdl-org/SDL.git GIT_TAG release-2.30.9 GIT_SHALLOW TRUE)
set(SDL2_STATIC ON CACHE BOOL "" FORCE)
set(SDL2_SHARED OFF CACHE BOOL "" FORCE)
set(SDL2_TEST OFF CACHE BOOL "" FORCE)
set(SDL2_DISABLE_SDL2MAIN OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(sdl2)

FetchContent_Declare(sdl2ttf GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git GIT_TAG release-2.22.0 GIT_SHALLOW TRUE GIT_SUBMODULES "")
FetchContent_GetProperties(sdl2ttf)
if(NOT sdl2ttf_POPULATED)
  FetchContent_Populate(sdl2ttf)
endif()
add_library(gangqin_ttf STATIC "${sdl2ttf_SOURCE_DIR}/SDL_ttf.c")
target_include_directories(gangqin_ttf PUBLIC "${sdl2ttf_SOURCE_DIR}")
target_link_libraries(gangqin_ttf PUBLIC SDL2::SDL2-static freetype)

FetchContent_Declare(sdl2mixer GIT_REPOSITORY https://github.com/libsdl-org/SDL_mixer.git GIT_TAG release-2.8.0 GIT_SHALLOW TRUE GIT_SUBMODULES "")
set(SDL2MIXER_VENDORED ON CACHE BOOL "" FORCE)
set(SDL2MIXER_MP3 OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_OGG OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_FLAC OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_OPUS OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_MOD OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_MIDI OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_WAVPACK OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_TESTS OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(sdl2mixer)

add_executable(gangqin MACOSX_BUNDLE "${GANGQIN_ROOT}/main.cpp")
target_include_directories(gangqin PRIVATE
    "${sdl2_SOURCE_DIR}/include"
    "${sdl2ttf_SOURCE_DIR}"
    "${sdl2mixer_SOURCE_DIR}/include"
)
target_link_libraries(gangqin PRIVATE gangqin_ttf SDL2_mixer::SDL2_mixer-static SDL2::SDL2-static freetype)
if(TARGET SDL2::SDL2main)
  target_link_libraries(gangqin PRIVATE SDL2::SDL2main)
else()
  target_sources(gangqin PRIVATE "${sdl2_SOURCE_DIR}/src/main/uikit/SDL_uikit_main.c")
endif()

target_link_libraries(gangqin PRIVATE
  "-framework UIKit" "-framework Foundation" "-framework CoreFoundation"
  "-framework CoreGraphics" "-framework QuartzCore" "-framework CoreVideo"
  "-framework CoreAudio" "-framework AudioToolbox" "-framework AVFoundation"
  "-framework CoreMotion" "-framework CoreHaptics" "-framework GameController"
  "-framework CoreBluetooth" "-framework Metal" "-framework OpenGLES"
  "-framework ImageIO" -lobjc)

set_target_properties(gangqin PROPERTIES
  OUTPUT_NAME "gangqin"
  MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist"
  MACOSX_BUNDLE_BUNDLE_NAME "gangqin"
  MACOSX_BUNDLE_GUI_IDENTIFIER "com.twzycenming.gangqin"
  MACOSX_BUNDLE_BUNDLE_VERSION "1.0"
  MACOSX_BUNDLE_SHORT_VERSION_STRING "1.0"
  XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "NO"
  XCODE_ATTRIBUTE_CODE_SIGNING_REQUIRED "NO"
  XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY ""
  XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET "15.0"
  XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2"
  XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "com.twzycenming.gangqin"
  XCODE_ATTRIBUTE_ENABLE_BITCODE "NO")

foreach(font IN ITEMS sun.ttf Bravura.otf)
  if(NOT EXISTS "${GANGQIN_ROOT}/fonts/${font}")
    message(FATAL_ERROR "Missing font: ${GANGQIN_ROOT}/fonts/${font}")
  endif()
  set_source_files_properties("${GANGQIN_ROOT}/fonts/${font}" PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
  target_sources(gangqin PRIVATE "${GANGQIN_ROOT}/fonts/${font}")
endforeach()
