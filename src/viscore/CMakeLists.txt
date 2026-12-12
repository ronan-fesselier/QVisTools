#==============================================================================
# viscore
#==============================================================================

add_library(viscore STATIC
    codebooks/CodebookValues.cpp

    gmod/AncestorPath.cpp
    gmod/GmodNodeResolution.cpp
    gmod/GmodPathLocation.cpp
    gmod/NodeCategory.cpp
    gmod/Pmod.cpp
    gmod/PmodNode.cpp
    gmod/SearchIndex.cpp

    id/LocalId.cpp
    id/ParseId.cpp
    id/UniversalId.cpp

    transport/datachannel/DataChannel.cpp
    transport/datachannel/DataChannelId.cpp
    transport/datachannel/DataChannelListPackage.cpp
    transport/datachannel/DataChannelType.cpp
    transport/datachannel/Format.cpp
    transport/datachannel/Header.cpp
    transport/datachannel/Import.cpp
    transport/datachannel/Property.cpp
    transport/datachannel/Range.cpp
    transport/datachannel/Restriction.cpp
    transport/datachannel/Unit.cpp
    transport/StringNormalization.cpp
)

set_target_properties(viscore
    PROPERTIES
        DEBUG_POSTFIX "${QVIS_TOOLS_DEBUG_POSTFIX}"
)

target_include_directories(viscore
    PUBLIC
        ${QVIS_TOOLS_SOURCE_DIR}
)

target_link_libraries(viscore
    PUBLIC
        dnv::vista::sdk
    PRIVATE
        qvistools::warnings
)
