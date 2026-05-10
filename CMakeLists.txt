cmake_minimum_required(VERSION 3.18)
project(smartfi VERSION 1.0)

include(CMakeLists.config)


set(TEST_SRCS
  bussines_logic.cpp
  )
include(FetchContent)
FetchContent_Declare(
  Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG        v3.11.0  # or a later release
)
FetchContent_MakeAvailable(Catch2)

find_package(wxWidgets REQUIRED COMPONENTS net core base)
if(wxWidgets_USE_FILE) # not defined in CONFIG mode
    include(${wxWidgets_USE_FILE})
endif()

# creating tests:
foreach(sourcefile ${TEST_SRCS})
  string(REPLACE ".cpp" "_test.cpp" testfile ${sourcefile})
  string(REPLACE ".cpp" "" testexecutable ${testfile})
  message(STATUS "${sourcefile} + ${testfile} => ${testexecutable}")
  add_executable(${testexecutable} ${sourcefile} ${testfile})
  target_link_libraries(${testexecutable} PRIVATE Catch2::Catch2WithMain)

  if(EXISTS "./${testexecutable}")
    # create ctest definitions (required by KDevelop's unit tests tool view)
    execute_process(COMMAND ./${testexecutable} --list-tests -v quiet
                    OUTPUT_VARIABLE test_case_names)
    string(REPLACE "\n" ";" test_cases "${test_case_names}")
    foreach(test_case ${test_cases})
      message(STATUS "TEST_CASE: \"${testexecutable} ${test_case}\"")
      add_test(NAME ${test_case} COMMAND ${testexecutable} ${test_case})
    endforeach()
  else()
    message(STATUS "if you want to run per testcase `ctest`s in you IDE")
    message(STATUS "rerun `cmake ..` after building the test executables")
    add_test(NAME ${testexecutable} COMMAND ${testexecutable})
  endif()
endforeach()

# creating main app:

set(GUI_SRCS
  app.cpp
  smartfi_ui.cpp
  smartfi_menubar.cpp
  smartfi_toolbar.cpp
  smartfi_sidebar.cpp
  bussines_logic.cpp)

add_executable(${PROJECT_NAME} ${GUI_SRCS})
target_link_libraries(${PROJECT_NAME} ${wxWidgets_LIBRARIES})
