#include "DataChannel.h"

#include <exception>

namespace viscore::datachannel
{
    using dnv::vista::sdk::transport::datachannel::DataChannel;

    DataChannelBuildResult buildDataChannel(const DataChannelFields& fields)
    {
        try
        {
            return { DataChannel{ fields.dataChannelId, fields.property }, dnv::vista::sdk::ParsingErrors{ {} } };
        }
        catch (const std::exception& e)
        {
            return { std::nullopt,
                     dnv::vista::sdk::ParsingErrors{
                         { { std::string{ DataChannelBuildErrorType::VALIDATION_ERROR }, e.what() } } } };
        }
    }
} // namespace viscore::datachannel
