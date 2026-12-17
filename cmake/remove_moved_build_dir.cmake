# Deletes a build folder that was configured somewhere else. CMake writes the
# folder's full path into its CMakeCache.txt and refuses to use the folder from
# any other path, so a checkout that is renamed or moved cannot build until its
# old build folders are gone. Every launcher runs this before it configures.
#
#   BUILD_DIR  the build folder the launcher is about to configure
if(NOT BUILD_DIR)
    message(FATAL_ERROR "remove_moved_build_dir.cmake needs BUILD_DIR")
endif()
set(cache "${BUILD_DIR}/CMakeCache.txt")
if(NOT EXISTS "${cache}")
    return()
endif()
file(STRINGS "${cache}" recorded REGEX "^CMAKE_CACHEFILE_DIR:INTERNAL=" LIMIT_COUNT 1)
string(REGEX REPLACE "^CMAKE_CACHEFILE_DIR:INTERNAL=" "" recorded "${recorded}")
# Real paths, so a folder reached through a link still counts as the same one.
file(REAL_PATH "${BUILD_DIR}" here)
if(EXISTS "${recorded}")
    file(REAL_PATH "${recorded}" recorded_here)
    if(WIN32)
        string(TOLOWER "${here}" here)
        string(TOLOWER "${recorded_here}" recorded_here)
    endif()
    if(recorded_here STREQUAL here)
        return()
    endif()
endif()
message(STATUS "${BUILD_DIR} was configured at ${recorded}; "
    "the checkout has moved since, so it is deleted and configured again.")
file(REMOVE_RECURSE "${BUILD_DIR}")
