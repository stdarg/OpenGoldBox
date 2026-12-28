# Imports a Godot project for the checks. Godot can crash as it exits the first
# import of a fresh project, after importing everything: 4.7.2 always does for the
# demos on Windows. The next import finds nothing to do and must exit cleanly.
foreach(attempt first second)
    execute_process(COMMAND "${GODOT}" --headless --editor --path "${PROJECT}" --import --quit
        RESULT_VARIABLE result TIMEOUT 240)
    if(result STREQUAL "0")
        return()
    endif()
    message("The ${attempt} import of ${PROJECT} ended with: ${result}")
endforeach()
message(FATAL_ERROR "The project did not import: ${PROJECT}")
