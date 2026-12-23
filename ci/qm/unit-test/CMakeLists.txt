##################################################################
#
# Coverage test build recipe
#
# This CMake file contains the recipe for building the coverage tests.
# It is invoked from the parent directory when unit tests are enabled.
#
##################################################################

# Create stubs (for external use)
add_library(bplib_qm_stubs STATIC
    stubs/bplib_qm_stubs.c
    stubs/bplib_qm_waitqueue_stubs.c
    stubs/bplib_qm_handlers.c
)

target_include_directories(bplib_qm_stubs PUBLIC
    $<TARGET_PROPERTY:bplib_qm,INTERFACE_INCLUDE_DIRECTORIES>
    stubs/
)

target_link_libraries(bplib_qm_stubs PUBLIC ut_assert)

# Exercise real pthread queue waits in native Linux builds. Isolate the
# dispatcher with a clock and job callback supplied by the test.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_executable(bplib_qm_wakeup
        bplib_qm_wakeup.c ../src/bplib_qm.c ../src/bplib_qm_waitqueue.c)
    target_include_directories(bplib_qm_wakeup PRIVATE
        $<TARGET_PROPERTY:bplib_qm,INCLUDE_DIRECTORIES>)
    target_compile_options(bplib_qm_wakeup PRIVATE -ffunction-sections -fdata-sections)
    target_link_libraries(bplib_qm_wakeup PRIVATE pthread
        -Wl,--gc-sections -Wl,--wrap=pthread_cond_timedwait)
    add_test(NAME bplib_qm_wakeup COMMAND bplib_qm_wakeup)
    set_tests_properties(bplib_qm_wakeup PROPERTIES TIMEOUT 10)
endif()
