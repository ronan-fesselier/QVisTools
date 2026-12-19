#==============================================================================
# QVisTools - QtApp
#==============================================================================

add_executable(${PROJECT_NAME}
    $<$<PLATFORM_ID:Windows>:${QVIS_TOOLS_DIR}/resources/icons/app.rc>
    ${QVIS_TOOLS_DIR}/resources/icons/icons.qrc

    main.cpp

    detail/LocalIdHighlighting.cpp

    DataChannelList/DataChannelFormWidget.cpp
    DataChannelList/DataChannelListTableWidget.cpp
    DataChannelList/DataChannelListTabWidget.cpp
    DataChannelList/DataChannelIdFormWidget.cpp
    DataChannelList/DataChannelTypeFieldWidget.cpp
    DataChannelList/FormatFieldWidget.cpp
    DataChannelList/HeaderFormWidget.cpp
    DataChannelList/JsonPreviewWidget.cpp
    DataChannelList/JsonSyntaxHighlighter.cpp
    DataChannelList/PropertyFormWidget.cpp
    DataChannelList/RangeFieldWidget.cpp
    DataChannelList/RestrictionFieldWidget.cpp
    DataChannelList/UnitFieldWidget.cpp

    GmodExplorer/GmodExplorer.cpp
    GmodExplorer/GmodSearchBar.cpp
    GmodExplorer/GmodSearchResultDelegate.cpp
    GmodExplorer/GmodTreeItemDelegate.cpp
    GmodExplorer/GmodTreeModel.cpp

    Id/GmodPathIndividualizeDialog.cpp
    Id/GmodPathItemSlot.cpp
    Id/IdPanel.cpp
    Id/LocalIdBuilderWidget.cpp
    Id/LocalIdConversionDialog.cpp
    Id/LocalIdTabWidget.cpp
    Id/MetadataTagRow.cpp
    Id/ParseIdWidget.cpp
    Id/UniversalIdBuilderWidget.cpp

    json/JsonSchemaValidator.cpp

    PmodExplorer/PmodTabWidget.cpp
    PmodExplorer/PmodTreeItemDelegate.cpp
    PmodExplorer/PmodTreeModel.cpp

    MainWindow/MainWindow.cpp

    shared/serialization/QJsonSerializableDocument.cpp
    shared/ChipTreeItemDelegate.cpp
    shared/CustomFieldRow.cpp
    shared/CustomFieldsEditor.cpp
    shared/ErrorsPanel.cpp
    shared/ExportFileNaming.cpp
    shared/GmodChipRenderer.cpp
)

if(WIN32)
    target_sources(${PROJECT_NAME} PRIVATE "${CMAKE_BINARY_DIR}/QVisTools.rc")
endif()

target_include_directories(${PROJECT_NAME}
    PRIVATE
        ${QVIS_TOOLS_SOURCE_DIR}
        ${QVIS_TOOLS_GENERATED_INCLUDE_DIR}
)

set_target_properties(${PROJECT_NAME}
    PROPERTIES
        DEBUG_POSTFIX "${QVIS_TOOLS_DEBUG_POSTFIX}"
        AUTOMOC ON
        AUTORCC ON
        WIN32_EXECUTABLE "$<NOT:$<CONFIG:Debug>>"
)

target_link_libraries(${PROJECT_NAME}
    PRIVATE
        Qt6::Widgets
        dnv::vista::sdk
        dnv::vista::sdk::schemas
        viscore
        qvistools::warnings
)
