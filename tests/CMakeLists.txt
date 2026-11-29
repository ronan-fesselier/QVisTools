#==============================================================================
# QVisTools - Tests
#==============================================================================

find_package(doctest 2.5.3)

if(doctest_FOUND)
    message(STATUS "Found doctest: ${doctest_DIR}")
else()
    set(FETCHCONTENT_UPDATES_DISCONNECTED ON)
    set(FETCHCONTENT_QUIET                OFF)

    include(FetchContent)

    FetchContent_Declare(
        doctest
        GIT_REPOSITORY https://github.com/doctest/doctest.git
        GIT_TAG        v2.5.3
        GIT_SHALLOW    TRUE
    )

    block(SCOPE_FOR VARIABLES)
        set(BUILD_SHARED_LIBS OFF)
        FetchContent_MakeAvailable(doctest)
    endblock()

    if(NOT TARGET doctest::doctest)
        message(FATAL_ERROR "doctest was fetched but target 'doctest::doctest' was not defined")
    endif()

    list(APPEND CMAKE_MODULE_PATH "${doctest_SOURCE_DIR}/scripts/cmake")
endif()

include(doctest)

function(add_doctest_executable NAME)
    cmake_parse_arguments(ARG "" "" "SOURCES;LIBRARIES" ${ARGN})

    add_executable(${NAME} ${ARG_SOURCES})

    set_target_properties(${NAME}
        PROPERTIES
            CXX_STANDARD          20
            CXX_STANDARD_REQUIRED ON
            CXX_EXTENSIONS        OFF
            DEBUG_POSTFIX         "${QVIS_TOOLS_DEBUG_POSTFIX}"
    )

    target_compile_definitions(${NAME}
        PRIVATE
            DOCTEST_CONFIG_USE_STD_HEADERS
    )

    if(NOT TARGET doctest::doctest_with_main)
        set(DOCTEST_MAIN_CPP "${CMAKE_CURRENT_BINARY_DIR}/${NAME}_doctest_main.cpp")
        file(WRITE "${DOCTEST_MAIN_CPP}"
            "#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN\n#include <doctest/doctest.h>\n")
        target_sources(${NAME} PRIVATE "${DOCTEST_MAIN_CPP}")
    endif()

    target_link_libraries(${NAME}
        PRIVATE
            $<IF:$<TARGET_EXISTS:doctest::doctest_with_main>,doctest::doctest_with_main,doctest::doctest>
            ${ARG_LIBRARIES}
    )

    doctest_discover_tests(${NAME})
endfunction()

add_subdirectory(app)
add_subdirectory(viscore)
