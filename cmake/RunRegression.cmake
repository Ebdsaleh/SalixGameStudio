# Top-level CMake -P regression entry validates configuration, invokes the shared suite driver and
# packages the resulting evidence.
# A failed suite must propagate a fatal CMake result while retaining the ZIP; the driver does not
# rebuild binaries.

cmake_minimum_required(VERSION 3.15)
include("${CMAKE_CURRENT_LIST_DIR}/SalixRegression.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/RegressionArchive.cmake")
get_filename_component(root "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
if(NOT DEFINED SALIX_CONFIGURATION OR SALIX_CONFIGURATION STREQUAL "")
    set(SALIX_CONFIGURATION Debug)
endif()
if(NOT SALIX_CONFIGURATION STREQUAL "Debug" AND NOT SALIX_CONFIGURATION STREQUAL "Release")
    message(FATAL_ERROR "Configuration must be Debug or Release")
endif()
if(NOT DEFINED SALIX_LOG_ROOT OR SALIX_LOG_ROOT STREQUAL "")
    if(IS_DIRECTORY "$ENV{USERPROFILE}/Desktop")
        set(SALIX_LOG_ROOT "$ENV{USERPROFILE}/Desktop/SalixRegressionLogs")
    elseif(IS_DIRECTORY "$ENV{USERPROFILE}" AND NOT "$ENV{USERPROFILE}" STREQUAL "")
        set(SALIX_LOG_ROOT "$ENV{USERPROFILE}/SalixRegressionLogs")
    else()
        message(FATAL_ERROR "Cannot locate a user log directory; specify an absolute log directory")
    endif()
endif()
if(NOT IS_ABSOLUTE "${SALIX_LOG_ROOT}")
    message(FATAL_ERROR "Log directory must be absolute")
endif()
set(bin "${root}/build/${SALIX_CONFIGURATION}")
salix_run_full_regression("${root}" "${SALIX_CONFIGURATION}" "${SALIX_LOG_ROOT}"
    "${bin}/SalixEngine_tests.exe"
    "${bin}/SalixEditor_tests.exe"
    "${bin}/Game_tests.exe" result log)
# Package regardless of suite verdict. Desktop is preferred even with a
# custom log root; if no Desktop is available, package beside the log runs.
if(NOT "$ENV{USERPROFILE}" STREQUAL "" AND IS_DIRECTORY "$ENV{USERPROFILE}/Desktop")
    set(archive_root "$ENV{USERPROFILE}/Desktop")
else()
    set(archive_root "${SALIX_LOG_ROOT}")
endif()
salix_package_regression("${log}" "${archive_root}" archive_result zip)
if(NOT archive_result EQUAL 0)
    message(FATAL_ERROR "Regression result=${result}; ZIP packaging failed; preserve ${log}")
endif()
if(NOT result EQUAL 0)
    message(FATAL_ERROR "Full regression failed; preserve and inspect ${zip}")
endif()
