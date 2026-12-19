#==============================================================================
# QVisTools - App Tests
#==============================================================================

file(GLOB_RECURSE APP_TESTS_SOURCES CONFIGURE_DEPENDS "*.cpp")

add_doctest_executable(app-tests
    SOURCES
        ${APP_TESTS_SOURCES}
        "${QVIS_TOOLS_SOURCE_DIR}/app/json/JsonSchemaValidator.cpp"
        "${QVIS_TOOLS_SOURCE_DIR}/app/shared/serialization/QJsonSerializableDocument.cpp"
        "${QVIS_TOOLS_SOURCE_DIR}/app/shared/ExportFileNaming.cpp"
        "${QVIS_TOOLS_SOURCE_DIR}/app/PmodExplorer/PmodTreeModel.cpp"
    LIBRARIES
        Qt6::Core
        viscore
        dnv::vista::sdk
        qvistools::warnings
)

set_target_properties(app-tests
    PROPERTIES
        AUTOMOC ON
)

target_include_directories(app-tests
    PRIVATE
        ${QVIS_TOOLS_SOURCE_DIR}
)
