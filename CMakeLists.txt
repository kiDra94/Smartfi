cmake_minimum_required(VERSION 3.19)
project(smartfi VERSION 1.0)

include(CMakeLists.config)


# smartfi_logic.cpp is empty: its test has no test cases, and Catch2 v3 fails
# a run without tests, so it is not built as a test.
set(TEST_SRCS
  src/logic/db.cpp
  )
include(FetchContent)
FetchContent_Declare(
  Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG        v3.11.0  # or a later release
)
FetchContent_MakeAvailable(Catch2)

find_package(wxWidgets REQUIRED COMPONENTS webview net core base)
if(wxWidgets_USE_FILE) # not defined in CONFIG mode
    include(${wxWidgets_USE_FILE})
endif()

# creating tests:
foreach(sourcefile ${TEST_SRCS})
  string(REPLACE ".cpp" "_test.cpp" testfile ${sourcefile})
  string(REPLACE ".cpp" "" testname ${testfile})
  string(REPLACE "src/logic/" "" testname ${testname})
  message(STATUS "${sourcefile} + ${testfile} => ${testname}")
  add_executable(${testname} ${sourcefile} ${testfile})
  target_link_libraries(${testname} PRIVATE Catch2::Catch2WithMain)
  target_link_libraries(${testname} PRIVATE ${wxWidgets_LIBRARIES})
  target_include_directories(${testname} PRIVATE src src/ui src/logic)
  if(EXISTS "./${testname}")
    # create ctest definitions (required by KDevelop's unit tests tool view)
    execute_process(COMMAND ./${testname} --list-tests -v quiet
                    OUTPUT_VARIABLE test_case_names)
    string(REPLACE "\n" ";" test_cases "${test_case_names}")
    foreach(test_case ${test_cases})
      message(STATUS "TEST_CASE: \"${testname} ${test_case}\"")
      add_test(NAME ${test_case} COMMAND ${testname} ${test_case})
    endforeach()
  else()
    message(STATUS "if you want to run per testcase `ctest`s in you IDE")
    message(STATUS "rerun `cmake ..` after building the test executables")
    add_test(NAME ${testname} COMMAND ${testname})
  endif()
endforeach()

# creating main app:

set(GUI_SRCS
    src/app.cpp
    src/ui/smartfi_ui.cpp
    src/ui/smartfi_menubar.cpp
    src/ui/smartfi_toolbar.cpp
    src/ui/smartfi_sidebar.cpp
    src/ui/smartfi_dialog.cpp
    src/ui/smartfi_dialog_transaction.cpp
    src/ui/smartfi_dialog_standing_orders.cpp
    src/ui/smartfi_content.cpp
    src/logic/smartfi_logic.cpp
    src/logic/db.cpp)

add_executable(${PROJECT_NAME} ${GUI_SRCS})
target_link_libraries(${PROJECT_NAME} ${wxWidgets_LIBRARIES})
target_include_directories(${PROJECT_NAME} PRIVATE src src/ui src/logic)
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/web DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/src/mockdb.json DESTINATION ${CMAKE_CURRENT_BINARY_DIR})

# smartfi_core: domain + application, no wx, no database, no HTTP.
# Every *.cpp below src/core is picked up automatically, *_test.cpp files go
# into smartfi_core_tests. CONFIGURE_DEPENDS repeats the search on every
# build, so new files need no change here.

list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)

set(SMARTFI_STRICT_WARNINGS -Wall -Wextra -Wconversion -Werror)

file(GLOB_RECURSE CORE_ALL CONFIGURE_DEPENDS src/core/*.cpp)
set(CORE_SRCS ${CORE_ALL})
set(CORE_TESTS ${CORE_ALL})
list(FILTER CORE_SRCS EXCLUDE REGEX "_test\\.cpp$")
list(FILTER CORE_TESTS INCLUDE REGEX "_test\\.cpp$")

add_library(smartfi_core STATIC ${CORE_SRCS})
target_include_directories(smartfi_core PUBLIC src/core)
target_compile_definitions(smartfi_core PUBLIC SMARTFI_VERSION="${PROJECT_VERSION}")
target_compile_options(smartfi_core PRIVATE ${SMARTFI_STRICT_WARNINGS})

add_executable(smartfi_core_tests ${CORE_TESTS})
target_link_libraries(smartfi_core_tests PRIVATE smartfi_core Catch2::Catch2WithMain)
target_compile_options(smartfi_core_tests PRIVATE ${SMARTFI_STRICT_WARNINGS})
catch_discover_tests(smartfi_core_tests)
