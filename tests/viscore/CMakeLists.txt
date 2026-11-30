#==============================================================================
# viscore - Tests
#==============================================================================

file(GLOB_RECURSE VIS_CORE_TESTS_SOURCES CONFIGURE_DEPENDS "*.cpp")

add_doctest_executable(viscore-tests
    SOURCES
        ${VIS_CORE_TESTS_SOURCES}
    LIBRARIES
        viscore
        dnv::vista::sdk::schemas
        qvistools::warnings
)
