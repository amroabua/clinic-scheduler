cmake_minimum_required(VERSION 3.14)
project(ClinicScheduler CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(CLINIC_COVERAGE "Build with code coverage flags (gcc/clang)" OFF)
if(CLINIC_COVERAGE)
    add_compile_options(--coverage -O0 -g)
    add_link_options(--coverage)
endif()

# All the classes, shared by the console app, the tests and (later) the GUI.
add_library(clinic_core
    src/Date.cpp
    src/ClockTime.cpp
    src/Procedure.cpp
    src/Person.cpp
    src/Patient.cpp
    src/Doctor.cpp
    src/Event.cpp
    src/Clinic.cpp
    src/InputUtils.cpp
)
target_include_directories(clinic_core PUBLIC include)

# Console app: runs anywhere with just a compiler.
add_executable(clinic app/main.cpp)
target_link_libraries(clinic PRIVATE clinic_core)

# Unit tests: run with  ctest --test-dir build  or  ./build/clinic_tests
enable_testing()
add_executable(clinic_tests tests/test_main.cpp)
target_link_libraries(clinic_tests PRIVATE clinic_core)
add_test(NAME clinic_tests COMMAND clinic_tests)

# GUI (optional): only built if wxWidgets is installed.
find_package(wxWidgets COMPONENTS core base QUIET)
if(wxWidgets_FOUND)
    include(${wxWidgets_USE_FILE})
    add_executable(clinic_gui gui/UtilityWindow.cpp)
    target_link_libraries(clinic_gui PRIVATE clinic_core ${wxWidgets_LIBRARIES})
endif()
