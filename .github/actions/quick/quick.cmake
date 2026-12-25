# Quick builds for pull requests and test versions: no link-time optimisation. JUCE optimises the whole plugin once more
# while linking, for every format and on the Mac for both processors: that is most of a build's time. A release is
# configured without this file, exactly as before.
# Used with -DCMAKE_PROJECT_INCLUDE=<this file>
if(NOT DEFINED SWTD_QUICK)
    set(SWTD_QUICK 1)
    function(swtd_quick)
        if(TARGET juce_recommended_lto_flags)
            set_target_properties(juce_recommended_lto_flags PROPERTIES
                INTERFACE_COMPILE_OPTIONS "" INTERFACE_LINK_OPTIONS "" INTERFACE_LINK_LIBRARIES "")
            message(STATUS "quick build: no link-time optimisation")
        endif()
    endfunction()
    cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL swtd_quick)
endif()
