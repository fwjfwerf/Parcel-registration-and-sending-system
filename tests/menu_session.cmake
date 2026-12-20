cmake_minimum_required(VERSION 3.16)

# Each test run gets a private registry shared only by its three sessions.
string(RANDOM LENGTH 16 ALPHABET "0123456789abcdef" token)
set(work "${CMAKE_CURRENT_BINARY_DIR}/menu-${token}")
if(EXISTS "${work}")
    message(FATAL_ERROR "Test directory already exists: ${work}")
endif()
file(MAKE_DIRECTORY "${work}")

function(run_session name)
    string(JOIN "\n" input ${ARGN} 0)
    file(WRITE "${work}/input.txt" "${input}\n")
    execute_process(
        COMMAND "${PROGRAM}"
        WORKING_DIRECTORY "${work}"
        INPUT_FILE "${work}/input.txt"
        OUTPUT_VARIABLE output
        ERROR_VARIABLE errors
        RESULT_VARIABLE result
        TIMEOUT 10
    )
    if(NOT result STREQUAL "0" OR NOT errors STREQUAL "" OR output MATCHES "Input closed")
        message(FATAL_ERROR "${name} failed (${result}): ${errors}\n${output}")
    endif()
    set(${name} "${output}" PARENT_SCOPE)
endfunction()

function(expect session text)
    string(FIND "${${session}}" "${text}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "${session}: missing '${text}' in:\n${${session}}")
    endif()
endfunction()

# Reject an early payment, a zero weight and an underpayment before handover.
run_session(intake
    x 2
    1 "Alex King" "Maya Lane" "8 First Street"
    1 "Nora Page" "Maya Lane" "90 Green Road"
    5 1
    4 1 0 905
    4 1 1250 905
    5 1 83.04
    5 1 83.05
    6 1
    8 1
)
expect(intake "Enter a whole number.")
expect(intake "No parcels registered.")
expect(intake "Current status: Received. Expected: Assessed.")
expect(intake "Weight must be positive.")
expect(intake "Amount due: 83.05 UAH")
expect(intake "Payment must equal the shipping fee.")
expect(intake "Payment accepted.")
expect(intake "Tracking number: PKG-000001")
expect(intake "Status: In transit")

# Resume by tracking number, try to skip the courier, then deliver in order.
run_session(delivery 7 PKG-000099 7 PKG-000001 10 1 9 1 10 1 2)
expect(delivery "Parcels loaded: 2")
expect(delivery "Tracking number not found.")
expect(delivery "Parcel #1\nStatus: In transit")
expect(delivery "Current status: In transit. Expected: Out for delivery.")
expect(delivery "Status: Out for delivery")
expect(delivery "#1  Alex King -> Maya Lane  |  Delivered")
expect(delivery "#2  Nora Page -> Maya Lane  |  Received")

# A repeated confirmation must not change the history or the saved registry.
file(READ "${work}/parcels.txt" before)
run_session(review 10 1 7 PKG-000001 3 2)
expect(review "Current status: Delivered. Expected: Out for delivery.")
expect(review "Parcel #1\nStatus: Delivered")
expect(review "Parcel #2\nStatus: Received")
expect(review [=[Status history:
  1. Received
  2. Assessed
  3. Paid
  4. Tracking assigned
  5. In transit
  6. Out for delivery
  7. Delivered

PARCEL SERVICE]=])
file(READ "${work}/parcels.txt" after)
if(NOT before STREQUAL after)
    message(FATAL_ERROR "Reviewing a delivered parcel changed the registry")
endif()

file(REMOVE_RECURSE "${work}")
