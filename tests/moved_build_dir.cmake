# A checkout that is renamed builds again: cmake/remove_moved_build_dir.cmake
# deletes the build folder it left behind, and keeps one that has not moved.
# A small project is configured, its folder renamed as a renamed checkout's
# would be, and configured again where it now is.
#
#   GUARD  cmake/remove_moved_build_dir.cmake
#   WORK   scratch folder
file(REMOVE_RECURSE "${WORK}")
set(before "${WORK}/Old Name")
set(after "${WORK}/New Name")
file(MAKE_DIRECTORY "${before}")
file(WRITE "${before}/CMakeLists.txt" "cmake_minimum_required(VERSION 3.24)\nproject(moved NONE)\n")

function(configure checkout)
    execute_process(COMMAND "${CMAKE_COMMAND}" -S "${checkout}" -B "${checkout}/build"
        RESULT_VARIABLE result OUTPUT_QUIET ERROR_VARIABLE errors)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "Configuring ${checkout} failed:\n${errors}")
    endif()
endfunction()

function(run_guard checkout)
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DBUILD_DIR=${checkout}/build" -P "${GUARD}"
        RESULT_VARIABLE result OUTPUT_VARIABLE said ERROR_VARIABLE errors)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "The guard failed for ${checkout}:\n${errors}")
    endif()
    set(said "${said}${errors}" PARENT_SCOPE)
endfunction()

configure("${before}")
file(WRITE "${before}/build/kept.txt" "")
run_guard("${before}")
if(NOT EXISTS "${before}/build/kept.txt")
    message(FATAL_ERROR "The guard deleted a build folder that had not moved")
endif()

file(RENAME "${before}" "${after}")
run_guard("${after}")
if(EXISTS "${after}/build")
    message(FATAL_ERROR "The guard kept the renamed checkout's old build folder")
endif()
if(NOT said MATCHES "configured at .*Old Name/build")
    message(FATAL_ERROR "The guard did not say why it deleted the folder:\n${said}")
endif()
configure("${after}")

file(REMOVE_RECURSE "${WORK}")
message("Moved build folder guard passed")
