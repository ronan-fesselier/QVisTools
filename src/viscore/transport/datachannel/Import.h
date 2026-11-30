#pragma once

#include <dnv/vista/sdk/transport/datachannel/DataChannel.h>

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace viscore::datachannel
{
    struct ImportSkippedDataChannel
    {
        std::size_t index;
        std::string label;
        std::string reason;
    };

    struct ImportResult
    {
        std::optional<dnv::vista::sdk::transport::datachannel::DataChannelListPackage> package;
        std::vector<ImportSkippedDataChannel> skippedDataChannels;
        std::vector<std::string> fatalErrors;
    };

    [[nodiscard]] ImportResult importDataChannelList(std::string_view json);
} // namespace viscore::datachannel
