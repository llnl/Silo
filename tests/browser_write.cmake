# Create a directory to work in
file(MAKE_DIRECTORY "${WORK}")
execute_process(COMMAND "${GENERATOR}" "${DRIVER}"
    WORKING_DIRECTORY "${WORK}" RESULT_VARIABLE rc)
if(NOT rc STREQUAL "0")
    message(FATAL_ERROR "Cannot generate test file: ${rc}")
endif()

# Set name of silo database to use for testing
set(db "${WORK}/all_objects.${EXT}")

#
# Run the browser and confirm that it exits as expected.
# A crash or failure to launch is always a test failure,
# even when we expect the browser to reject an operation.
#
function(run_browser expected)

    execute_process(
        COMMAND "${BROWSER}" -q --proper-exit-code
            ${ARGN} "${db}"
        WORKING_DIRECTORY "${WORK}"
        RESULT_VARIABLE exit_status
        OUTPUT_VARIABLE output
        ERROR_VARIABLE err
    )

    # Check for abnormal process termination.
    if(NOT exit_status MATCHES "^[0-9]+$")
        message(FATAL_ERROR
            "Browser terminated abnormally: ${exit_status}")
    endif()

    # Check whether the browser succeeded or failed
    # as expected.
    if(expected STREQUAL "ok")
        if(NOT exit_status EQUAL 0)
            message(FATAL_ERROR
                "Browser unexpectedly failed: ${output} ${err}")
        endif()
    elseif(expected STREQUAL "fail")
        if(exit_status EQUAL 0)
            message(FATAL_ERROR
                "Browser unexpectedly succeeded")
        endif()
    else()
        message(FATAL_ERROR
            "Invalid expected outcome: ${expected}")
    endif()

    # Make browser output available to the calling scope
    # for subsequent checks of the returned values.
    set(browser_output "${output}" PARENT_SCOPE)

endfunction()

# Create a few different arrays
run_browser(ok -W -e "write new_ints int {10,20,30,40,50}"
    -e "write new_matrix (array 2 3 float) {1,2,3,4,5,6}"
    -e "write new_fill (array 2 3 double) 7.25")

# Confirm we can read values from the new arrays created above
run_browser(ok -e "new_ints[4]" -e "new_matrix[1,2]" -e "new_fill[1,2]")
foreach(value IN ITEMS 50 6 7.25)
    if(NOT browser_output MATCHES "${value}")
        message(FATAL_ERROR "Missing expected value ${value}: ${browser_output}")
    endif()
endforeach()

# Try a bunch of cases that should fail
run_browser(fail -e "write readonly int {1,2}")
run_browser(fail -W -e "write new_ints int {1,2}")
run_browser(fail -W -e "write bad_count (array 2 3 int) {1,2}")
run_browser(fail -W -e "write bad_dim (array 0 int) 1")
run_browser(fail -W -e "write huge (array 100000 100000 int) 1")
run_browser(fail -W -e "write bad_type short 100000")
run_browser(fail -W -e "write bad_value int 1.5")

# Confirm we can still read a value from new_ints
run_browser(ok -e "new_ints[4]")
if(NOT browser_output MATCHES "50")
    message(FATAL_ERROR "Existing variable changed: ${browser_output}")
endif()
