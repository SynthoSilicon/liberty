# Sources are listed explicitly (no globbing).
le_add_extension(liberty
    # The core: no Tcl or GUI dependency. include/liberty/ is the public C++
    # API that dependents use (#include "liberty/compiled.hpp").
    CORE_SOURCES
        src/liberty.cpp
        src/builder.cpp
        src/compiled.cpp
        src/function.cpp
        src/parser.cpp
        src/report.cpp
        src/session.cpp
        src/store.cpp
        src/util/match.cpp
        src/util/sha256.cpp
        src/util/tcl_list.cpp
        src/util/units.cpp
    CORE_INCLUDE  include
    LINK          le::tbb
    TESTS
        tests/unit/builder_test.cpp
        tests/unit/function_test.cpp
        tests/unit/parser_test.cpp
        tests/unit/sequential_test.cpp
        tests/unit/ccs_test.cpp
        tests/unit/ocv_test.cpp
        tests/unit/noise_test.cpp
        tests/unit/mv_test.cpp
        tests/unit/store_test.cpp
        tests/unit/interpolate_test.cpp
        tests/unit/match_test.cpp
        tests/unit/sha256_test.cpp
        tests/unit/tcl_list_test.cpp
        tests/unit/units_test.cpp
    # Tcl commands: SWIG declarations and their C functions (le_tcl only).
    TCL_SWIG      tcl/liberty.i
    TCL_SOURCES   tcl/liberty_tcl.cpp
)

# Dependents' C++ tests read the synthetic libraries too: the directory is a
# property of liberty_core (get_target_property(dir liberty_core LIBERTY_TEST_DATA_DIR)).
set_property(TARGET liberty_core PROPERTY LIBERTY_TEST_DATA_DIR "${CMAKE_CURRENT_LIST_DIR}/tests/data/liberty")

# C++ tests find their data files here (tests/data/...).
if(TARGET liberty_tests)
    target_compile_definitions(liberty_tests PRIVATE LIBERTY_TEST_DATA_DIR="${CMAKE_CURRENT_LIST_DIR}/tests/data")
    # store_test runs build_files in a task_arena.
    target_link_libraries(liberty_tests PRIVATE le::tbb)
endif()

# Warning-free under -Wall -Wextra. Layout Engine's headers are included as
# system headers, so their warnings don't drown ours.
get_target_property(liberty_le_includes le::extension_sdk INTERFACE_INCLUDE_DIRECTORIES)
foreach(target liberty_core liberty_tests liberty_tcl)
    if(TARGET ${target})
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wno-missing-field-initializers)
        if(liberty_le_includes)
            target_include_directories(${target} SYSTEM PRIVATE ${liberty_le_includes})
        endif()
    endif()
endforeach()

# gzip-compressed Liberty files, when zlib is available.
find_package(ZLIB)
if(ZLIB_FOUND)
    target_link_libraries(liberty_core PRIVATE ZLIB::ZLIB)
    target_compile_definitions(liberty_core PRIVATE LIBERTY_HAVE_ZLIB)
    if(TARGET liberty_tests)
        target_link_libraries(liberty_tests PRIVATE ZLIB::ZLIB)
        target_compile_definitions(liberty_tests PRIVATE LIBERTY_HAVE_ZLIB)
    endif()
endif()
