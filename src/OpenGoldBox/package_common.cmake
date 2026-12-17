# What the Windows, macOS and Linux packages share: the third-party notices and the
# check that a package holds only what a player should get.

# Writes THIRD-PARTY-NOTICES.txt to OUTPUT, ending with EXTRA_NOTICES. Uses
# GODOT, NOTICES_SCRIPT and GODOT_CPP_LICENSE from the calling script.
function(write_third_party_notices output extra_notices)
    set(engine_file "${output}.engine")
    execute_process(
        COMMAND "${GODOT}" --headless --script "${NOTICES_SCRIPT}" -- "${engine_file}"
        RESULT_VARIABLE result OUTPUT_QUIET ERROR_VARIABLE errors)
    if(NOT result EQUAL 0 OR NOT EXISTS "${engine_file}")
        message(FATAL_ERROR "Cannot write the Godot Engine notices (${result}): ${errors}")
    endif()
    file(READ "${engine_file}" engine_notices)
    file(REMOVE "${engine_file}")
    file(READ "${GODOT_CPP_LICENSE}" godot_cpp_license)
    file(READ "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../data/rules/srd-5.2.1/FRENCH-TERMINOLOGY.txt" french_terminology)
    file(READ "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/godot/fonts/LICENSE.DejaVu.txt" font_license)
    file(WRITE "${output}"
        "OpenGoldBox includes the following third-party software.\n\n"
        "The Gold Box games are not included. OpenGoldBox reads the game files from a\n"
        "copy the player owns and installs separately.\n\n"
        "================================================================================\n"
        "SRD attribution\n\n"
        "This work includes material from the System Reference Document 5.2.1\n"
        "(“SRD 5.2.1”) by Wizards of the Coast LLC, available at\n"
        "https://www.dndbeyond.com/srd. The SRD 5.2.1 is licensed under the Creative\n"
        "Commons Attribution 4.0 International License, available at\n"
        "https://creativecommons.org/licenses/by/4.0/legalcode.\n\n"
        "This work includes material from the System Reference Document 5.1\n"
        "(“SRD 5.1”) by Wizards of the Coast LLC, available at\n"
        "https://dnd.wizards.com/resources/systems-reference-document. The SRD 5.1 is\n"
        "licensed under the Creative Commons Attribution 4.0 International License,\n"
        "available at https://creativecommons.org/licenses/by/4.0/legalcode.\n"
        "OpenGoldBox uses its Orc and Lizardfolk stat blocks, which the SRD 5.2.1 does\n"
        "not include.\n\n"
        "OpenGoldBox extracts a subset of the reference data and implements a limited set\n"
        "of combat mechanics, character creation and advancement. The fixed party and the\n"
        "Slums leaders' armor and weapons are authored additions. The character creator's\n"
        "unlimited full-set attribute rerolls are an OpenGoldBox customization.\n\n"
        "================================================================================\n"
        "${engine_notices}\n"
        "================================================================================\n"
        "godot-cpp (C++ bindings for GDExtension)\n\n"
        "${godot_cpp_license}\n"
        "French game terminology\n\n${french_terminology}\n"
        "================================================================================\n"
        "DejaVu fonts\n\n"
        "${font_license}\n"
        "${extra_notices}")
endfunction()

# A player supplies the original game; a package must hold none of its files.
# Stops on any file the MD5_MANIFEST names, any .DAX, a settings.cfg, a .TMP or
# the new art, which is a separate download.
function(check_package_files package_folder)
    file(READ "${MD5_MANIFEST}" manifest)
    string(JSON original_count LENGTH "${manifest}" files)
    math(EXPR last "${original_count} - 1")
    set(original_names "")
    foreach(index RANGE ${last})
        string(JSON name MEMBER "${manifest}" files ${index})
        string(TOUPPER "${name}" name)
        list(APPEND original_names "${name}")
    endforeach()
    file(GLOB_RECURSE packaged RELATIVE "${package_folder}" "${package_folder}/*")
    foreach(path IN LISTS packaged)
        get_filename_component(name "${path}" NAME)
        string(TOUPPER "${name}" upper)
        if(upper IN_LIST original_names OR upper MATCHES "\\.DAX$")
            message(FATAL_ERROR "The package contains an original game file: ${path}")
        endif()
        if(upper STREQUAL "SETTINGS.CFG" OR upper MATCHES "\\.TMP$")
            message(FATAL_ERROR "The package contains a development leftover: ${path}")
        endif()
        # The new art is a separate download (new-art-pack).
        if(path MATCHES "data/art/(walls|missiles|closeups)/" OR path MATCHES "data/monsters/.*\\.png$"
                OR upper STREQUAL "NEW-ART-PACK.JSON")
            message(FATAL_ERROR "The package contains the new art, a separate download: ${path}")
        endif()
    endforeach()
endfunction()
