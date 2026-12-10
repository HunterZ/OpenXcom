cmake_minimum_required ( VERSION 3.5 )

project ( OpenXcom )

set ( CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake/modules" )
include(BuildType)
include(GNUInstallDirs)

# For yaml-cpp
set (CMAKE_CXX_STANDARD 11)
# use std=c++11 rather than std=gnu++11
set (CMAKE_CXX_EXTENSIONS OFF)

option ( DEV_BUILD "Development Build. Disable this for release builds" ON )
option ( BUILD_PACKAGE "Prepares build for creation of a package with CPack" ON )
option ( ENABLE_WARNING "Always show warnings (even for release builds)" OFF )
option ( FATAL_WARNING "Treat warnings as errors" OFF )
option ( ENABLE_CLANG_ANALYSIS "When building with clang, enable the static analyzer" OFF )
option ( CHECK_CCACHE "Check if ccache is installed and use it" OFF )
set ( MSVC_WARNING_LEVEL 3 CACHE STRING "Visual Studio warning levels" )
option ( FORCE_INSTALL_DATA_TO_BIN "Force installation of data to binary directory" OFF )
set ( DATADIR "" CACHE STRING "Where to search for datafiles" )
set ( OPENXCOM_VERSION_STRING "" CACHE STRING "Version string (after x.x)" )

if ( CMAKE_SYSTEM_NAME STREQUAL "NintendoWii" )
  option ( NO_MALLOC_MEM2 "Confine Wii heap to MEM1 only (diagnostic: avoid MEM1→MEM2 transition)" OFF )
endif ()

if ( CHECK_CCACHE )
  find_program( CCACHE_PROGRAM ccache )
  if( NOT CCACHE_PROGRAM )
    message ( "CCACHE requested but not found on the system." )
  else ()
    set_property( GLOBAL PROPERTY RULE_LAUNCH_COMPILE "${CCACHE_PROGRAM}" )
    set_property( GLOBAL PROPERTY RULE_LAUNCH_LINK "${CCACHE_PROGRAM}" )
    message ( "found CCACHE (${CCACHE_PROGRAM})" )
  endif()
endif ()

if ( WIN32 )
  set ( default_deps_dir "${CMAKE_SOURCE_DIR}/deps" )
endif ()

if ( APPLE )
  set ( MACOS_SDLMAIN_M_PATH "${CMAKE_SOURCE_DIR}/src/apple/SDLMain.m" CACHE STRING "Path to SDLMain.m file" )
  option ( CREATE_BUNDLE "Create a Mac OS application bundle" ON )
  if ( NOT EXISTS "${MACOS_SDLMAIN_M_PATH}" )
    message ( FATAL_ERROR "On Mac OS, SDLMain.m is required. Please set the MACOS_SDLMAIN_M_PATH variable" )
  endif ()
endif ()

set ( DEPS_DIR "${default_deps_dir}" CACHE STRING "Dependencies directory" )

# Add check for library (SDL_gfx, yaml-cpp )
if ( IS_DIRECTORY ${DEPS_DIR}/include )
   include_directories ( SYSTEM ${DEPS_DIR}/include/SDL ${DEPS_DIR}/include/yaml-cpp ${DEPS_DIR}/include )
   if ( CMAKE_CL_64 )
     link_directories ( ${DEPS_DIR}/lib/x64 )
   else ( )
     link_directories ( ${DEPS_DIR}/lib/Win32 )
   endif()
   set( SDL_LIBRARY SDL )
   set ( SDLGFX_LIBRARY SDL_gfx )
   set ( SDLMIXER_LIBRARY SDL_mixer )
   set ( SDLIMAGE_LIBRARY SDL_image )
   set ( YAMLCPP_LIBRARY yaml-cpp )
   set ( YAMLCPP_LIBRARY_DEBUG yaml-cppd )
   add_definitions( -DYAML_CPP_DLL )
else ( )
  if ( CMAKE_SYSTEM_NAME STREQUAL "NintendoWii" )
    # Wii needs to build a custom version of its SDL 1.2 port, but lacks CMake
    #  support, so use ExternalProject commands to get it sorted for
    #  find_package()
    set ( sdl12_PREFIX "${CMAKE_BINARY_DIR}/_deps/sdl12-install" )
    set ( sdl12_CONF "${CMAKE_CURRENT_SOURCE_DIR}/scripts/wii-sdl.conf" )
    set ( sdl12_PATCH "${CMAKE_CURRENT_SOURCE_DIR}/scripts/wii-sdl.patch" )
    set ( sdl12_VARS "${CMAKE_CURRENT_SOURCE_DIR}/scripts/wiivars.sh" )

    include(FetchContent)
    FetchContent_Declare ( sdl12
      URL "https://github.com/libsdl-org/SDL-1.2/archive/refs/tags/release-1.2.15.tar.gz"
    )
    FetchContent_Populate ( sdl12 )
    if ( EXISTS "${sdl12_SOURCE_DIR}/README.ogc" )
      message ( STATUS "Skipping Wii SDL 1.2 patch step" )
    else ()
      message ( STATUS "Performing Wii SDL 1.2 patch step" )
      find_package ( Patch REQUIRED )
      execute_process (
        COMMAND ${Patch_EXECUTABLE} -p1 --batch --forward -i "${sdl12_PATCH}"
        WORKING_DIRECTORY "${sdl12_SOURCE_DIR}"
        COMMAND_ERROR_IS_FATAL ANY
      )
    endif ()
    if ( EXISTS "${sdl12_SOURCE_DIR}/configure" )
      message ( STATUS "Skipping Wii SDL 1.2 configure+build step" )
    else ()
      message ( STATUS "Performing Wii SDL 1.2 configure+build step" )
      execute_process (
        COMMAND /bin/bash -c "source ${sdl12_VARS} && cd ${sdl12_SOURCE_DIR} && ./autogen.sh && CONFIG_SITE=${sdl12_CONF} ./configure --prefix=${sdl12_PREFIX} --host=powerpc-eabi --disable-shared --enable-static --enable-nintendo-wii && make"
        COMMAND_ERROR_IS_FATAL ANY
      )
    endif ()
    if ( EXISTS "${sdl12_PREFIX}/lib/libSDL.a" )
      message ( STATUS "Skipping Wii SDL 1.2 install step" )
    else ()
      message ( STATUS "Performing Wii SDL 1.2 install step" )
      execute_process (
        COMMAND /bin/bash -c "source ${sdl12_VARS} && cd ${sdl12_SOURCE_DIR} && make install"
        COMMAND_ERROR_IS_FATAL ANY
      )
    endif ()

    list ( APPEND CMAKE_PREFIX_PATH "${sdl12_PREFIX}" )

    # Also need to build a custom version of SDL_Mixer
    set ( sdlmix_PREFIX "${CMAKE_BINARY_DIR}/_deps/sdlmix-install" )
    set ( sdlmix_PATCH "${CMAKE_CURRENT_SOURCE_DIR}/scripts/wii-sdlmix.patch" )
    set ( sdlmix_VARS "${CMAKE_CURRENT_SOURCE_DIR}/scripts/wiivars.sh" )

    include(FetchContent)
    FetchContent_Declare ( sdlmix
      URL "https://libsdl.org/projects/SDL_mixer/release/SDL_mixer-1.2.12.tar.gz"
    )
    FetchContent_Populate ( sdlmix )
    set ( sdlmix_PATCHED "${sdlmix_SOURCE_DIR}/PATCHED" )
    if ( EXISTS "${sdlmix_PATCHED}" )
      message ( STATUS "Skipping Wii SDL_mixer 1.2.12 patch step" )
    else ()
      message ( STATUS "Performing Wii SDL_mixer 1.2.12 patch step" )
      find_package ( Patch REQUIRED )
      execute_process (
        COMMAND ${Patch_EXECUTABLE} -p1 --batch --forward -i "${sdlmix_PATCH}"
        WORKING_DIRECTORY "${sdlmix_SOURCE_DIR}"
        COMMAND_ERROR_IS_FATAL ANY
      )
      file ( TOUCH "${sdlmix_PATCHED}" )
    endif ()
    if ( EXISTS "${sdlmix_SOURCE_DIR}/Makefile" )
      message ( STATUS "Skipping Wii SDL_mixer 1.2.12 configure+build step" )
    else ()
      message ( STATUS "Performing Wii SDL_mixer 1.2.12 configure+build step" )
      execute_process (
        COMMAND /bin/bash -c " \
          source ${sdlmix_VARS} \
          && cd ${sdlmix_SOURCE_DIR} \
          && ./autogen.sh \
          && LIBS='-lvorbis -logg -lm' ./configure \
            --prefix=${sdlmix_PREFIX} \
            --with-sdl-prefix=${sdl12_PREFIX} \
            --host=powerpc-eabi \
            --disable-shared \
            --enable-static \
            --enable-music-ogg \
            --disable-music-cmd \
            --enable-music-mod-modplug \
            --enable-music-mp3-mad-gpl \
          && make"
        COMMAND_ERROR_IS_FATAL ANY
      )
    endif ()
    if ( EXISTS "${sdlmix_PREFIX}/lib/libSDL_mixer.a" )
      message ( STATUS "Skipping Wii SDL_mixer 1.2.12 install step" )
    else ()
      message ( STATUS "Performing Wii SDL_mixer 1.2.12 install step" )
      execute_process (
        COMMAND /bin/bash -c " \
          source ${sdlmix_VARS} \
          && cd ${sdlmix_SOURCE_DIR} \
          && make install"
        COMMAND_ERROR_IS_FATAL ANY
      )
    endif ()

    list ( APPEND CMAKE_PREFIX_PATH "${sdlmix_PREFIX}" )
  endif ()
  find_package ( SDL2 COMPONENTS mixer gfx image)
  if ( CMAKE_SYSTEM_NAME STREQUAL "NintendoWii" )
    # pull down yaml-cpp since devkitpro's package is broken
    include ( FetchContent )
    set ( YAML_CPP_BUILD_TESTS   OFF CACHE BOOL "" FORCE )
    set ( YAML_CPP_BUILD_TOOLS   OFF CACHE BOOL "" FORCE )
    set ( YAML_CPP_BUILD_CONTRIB OFF CACHE BOOL "" FORCE )
    set ( YAML_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE )
    FetchContent_Declare (
      yaml-cpp
      GIT_REPOSITORY https://github.com/jbeder/yaml-cpp
      GIT_TAG        yaml-cpp-0.9.0
    )
    FetchContent_MakeAvailable ( yaml-cpp )
    set ( YAMLCPP_INCLUDE_DIR
      "${yaml-cpp_SOURCE_DIR}/include" CACHE PATH "" FORCE )
    set ( YAMLCPP_LIBRARY yaml-cpp CACHE STRING "" FORCE )
    set ( YAMLCPP_LIBRARY_DIRS "${YAML_CPP_BINARY_DIR}")
    set ( YAMLCPP_FOUND ON )
  else ()
    find_package ( Yaml_cpp 0.5.3)
  endif ()
  set ( YAMLCPP_LIBRARY_DEBUG ${YAMLCPP_LIBRARY} )

  if ( NOT SDL_FOUND )
    message ( FATAL_ERROR "Can't find SDL which is required" )
  else ()
    include_directories ( SYSTEM ${SDL_INCLUDE_DIR} )
    message ( "found SDL ${SDL_MAJOR}.${SDL_MINOR}.${SDL_MICRO} (${SDL_LIBRARY_DIRS}:${SDL_INCLUDE_DIR})" )
  endif ()

  if ( NOT SDLMIXER_FOUND )
    message ( FATAL_ERROR "Can't find SDL_mixer which is required" )
  else ()
    include_directories ( SYSTEM ${SDLMIXER_INCLUDE_DIR} )
    message ( "found SDL_mixer ${SDL_MIXER_MAJOR}.${SDL_MIXER_MINOR}.${SDL_MIXER_MICRO} (${SDL_MIXER_LIBRARY_DIRS}:${SDLMIXER_INCLUDE_DIR})" )
  endif ()

  if ( NOT SDLGFX_FOUND )
    message ( FATAL_ERROR "Can't find SDL_gfx which is required" )
  else ()
    include_directories ( SYSTEM ${SDLGFX_INCLUDE_DIR} )
    message ( "found SDL_gfx ${SDL_GFX_MAJOR}.${SDL_GFX_MINOR}.${SDL_GFX_MICRO} (${SDL_GFX_LIBRARY_DIRS}:${SDLGFX_INCLUDE_DIR})" )
  endif ()

  if ( NOT SDLIMAGE_FOUND )
    message ( FATAL_ERROR "Can't find SDL_image which is required" )
  else ()
    include_directories ( SYSTEM ${SDLIMAGE_INCLUDE_DIR} )
    message ( "found SDL_image ${SDL_IMAGE_MAJOR}.${SDL_IMAGE_MINOR}.${SDL_IMAGE_MICRO} (${SDL_IMAGE_LIBRARY_DIRS}:${SDLIMAGE_INCLUDE_DIR})" )
  endif ()

  if ( NOT YAMLCPP_FOUND )
    message ( FATAL_ERROR "Can't find yaml-cpp which is required" )
  else ()
    include_directories ( SYSTEM ${YAMLCPP_INCLUDE_DIR} )
    message ( "found yaml-cpp(${YAMLCPP_LIBRARY_DIRS}:${YAMLCPP_INCLUDE_DIR})" )
  endif ( NOT YAMLCPP_FOUND )
endif()

# Find OpenGL
set (OpenGL_GL_PREFERENCE LEGACY)
find_package ( OpenGL )
if ( NOT OPENGL_FOUND )
  message ( WARNING "Can't find OpenGL; how does that even happen?\n"
    "Continuing building without OpenGL support."
    )
  add_definitions(-D__NO_OPENGL)
else ()
    include_directories ( SYSTEM ${OPENGL_INCLUDE_DIR} )
    message ( "found openGL (${OPENGL_LIBRARIES})" )
endif ()

# Resolve backtraces
if ( WIN32 )
	link_libraries( dbghelp )
endif ()
if ( UNIX )
	link_libraries( ${CMAKE_DL_LIBS} )
endif ()

# Read version number
set ( file "${CMAKE_SOURCE_DIR}/src/version.h" )
file ( READ ${file} lines )
string ( REGEX MATCH "[.]*OPENXCOM_VERSION_SHORT \"([0-9]).([0-9])" version_line "${lines}" )
set ( CPACK_PACKAGE_VERSION_MAJOR ${CMAKE_MATCH_1} )
set ( CPACK_PACKAGE_VERSION_MINOR ${CMAKE_MATCH_2} )
set ( CPACK_PACKAGE_VERSION_PATCH "" )

if ( "${OPENXCOM_VERSION_STRING}" STREQUAL "" )
  find_package ( Git )
  if ( GIT_FOUND )
    message("git found: ${GIT_EXECUTABLE}")
    execute_process ( COMMAND ${GIT_EXECUTABLE} describe --dirty
      WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
      OUTPUT_VARIABLE git_describe_out
      ERROR_VARIABLE git_describe_error
      RESULT_VARIABLE git_describe_result
      )
    string ( REGEX MATCH "([a-z|0-9|.]*)-([0-9]*)-g([a-z|0-9]*)([-|a-z]*)" git_commit "${git_describe_out}" )
    set ( git_tag ${CMAKE_MATCH_1} )
    set ( git_nb_commit ${CMAKE_MATCH_2} )
    set ( git_commit ${CMAKE_MATCH_3} )
    set ( git_dirty ${CMAKE_MATCH_4} )
    set ( OPENXCOM_VERSION_STRING ".${git_commit}${git_dirty}" )
  endif()
endif()

add_definitions( -DGIT_BUILD=1 )

configure_file("${CMAKE_SOURCE_DIR}/src/git_version.h.in" "${CMAKE_CURRENT_BINARY_DIR}/git_version.h" )
include_directories ( "${CMAKE_CURRENT_BINARY_DIR}" )


if ( DEV_BUILD )
  # Append the commit to version number
  set ( CPACK_PACKAGE_VERSION_PATCH "${git_commit}${git_dirty}" )
  set ( CPACK_PACKAGE_VERSION "${CPACK_PACKAGE_VERSION_MAJOR}.${CPACK_PACKAGE_VERSION_MINOR}.${CPACK_PACKAGE_VERSION_PATCH}" )
else ()
  set ( CPACK_PACKAGE_INSTALL_DIRECTORY "${CPACK_NSIS_PACKAGE_NAME}" )
  set ( CPACK_PACKAGE_VERSION "${CPACK_PACKAGE_VERSION_MAJOR}.${CPACK_PACKAGE_VERSION_MINOR}" )
endif ()

if ( BUILD_PACKAGE AND NOT CMAKE_SYSTEM_NAME STREQUAL "NintendoWii" )
  if ( NOT DEV_BUILD )
    string ( LENGTH "${git_dirty}" is_dirty )
    if ( ${is_dirty} GREATER 0 )
      message ( FATAL_ERROR "Release package must be built from a clean tree" )
    endif ()
    if ( "${CMAKE_BUILD_TYPE}" STREQUAL "Debug" )
      message ( FATAL_ERROR "Release package can't be built from a debug build" )
    endif ()
  endif ( )

  if ( NOT CPACK_GENERATOR )
    set ( CPACK_GENERATOR "TXZ" )
  endif ()
  if ( NOT CPACK_SOURCE_GENERATOR )
    set ( CPACK_SOURCE_GENERATOR "TXZ" )
  endif ()

  set ( CPACK_PACKAGE_VENDOR "The OpenXcom project" )
  set ( CPACK_PACKAGE_DESCRIPTION_SUMMARY "Open-source clone of UFO: Enemy Unknown" )
  set ( CPACK_PACKAGE_DESCRIPTION_FILE "${CMAKE_SOURCE_DIR}/cmake/modules/Description.txt" )
  set ( CPACK_RESOURCE_FILE_README "${CMAKE_SOURCE_DIR}/README.md" )
  if ( NOT APPLE )
    set ( CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/LICENSE.txt" )
  endif ()
  set ( CPACK_PACKAGE_CONTACT "The OpenXcom project (http://www.openxcom.org)" )

  include ( LinuxDEB )
  include ( LinuxRPM )
  include ( nsis )
  include ( apple )
  include ( CPack )
  message ( "version:${CPACK_PACKAGE_VERSION_MAJOR}.${CPACK_PACKAGE_VERSION_MINOR}.${CPACK_PACKAGE_VERSION_PATCH}"
)
endif()

if ( NOT WIN32 AND NOT CMAKE_SYSTEM_NAME STREQUAL "NintendoWii" )
  install(FILES "${CMAKE_SOURCE_DIR}/res/linux/openxcom.desktop"
    DESTINATION "${CMAKE_INSTALL_FULL_DATAROOTDIR}/applications")
  install(FILES "${CMAKE_SOURCE_DIR}/res/linux/icons/openxcom_48x48.png"
    DESTINATION "${CMAKE_INSTALL_FULL_DATAROOTDIR}/icons/hicolor/48x48/apps" RENAME openxcom.png)
  install(FILES "${CMAKE_SOURCE_DIR}/res/linux/icons/openxcom_128x128.png"
    DESTINATION "${CMAKE_INSTALL_FULL_DATAROOTDIR}/icons/hicolor/128x128/apps" RENAME openxcom.png)
  install(FILES "${CMAKE_SOURCE_DIR}/res/linux/icons/openxcom.svg"
    DESTINATION "${CMAKE_INSTALL_FULL_DATAROOTDIR}/icons/hicolor/scalable/apps")
endif ()

add_subdirectory ( docs )
add_subdirectory ( src )
