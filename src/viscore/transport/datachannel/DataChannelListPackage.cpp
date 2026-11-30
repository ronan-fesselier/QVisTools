#include "DataChannelListPackage.h"

#include <exception>

namespace viscore::datachannel
{
    using dnv::vista::sdk::transport::datachannel::DataChannelList;
    using dnv::vista::sdk::transport::datachannel::DataChannelListPackage;
    using dnv::vista::sdk::transport::datachannel::Package;

    DataChannelListPackageBuildResult buildDataChannelListPackage(const DataChannelListPackageFields& fields)
    {
        try
        {
            DataChannelList dataChannelList{ fields.dataChannels };
            Package package{ fields.header, std::move(dataChannelList) };

            return { DataChannelListPackage{ std::move(package) }, dnv::vista::sdk::ParsingErrors{ {} } };
        }
        catch (const std::exception& e)
        {
            return {
                std::nullopt,
                dnv::vista::sdk::ParsingErrors{
                    { { std::string{ DataChannelListPackageBuildErrorType::DUPLICATE_DATA_CHANNEL }, e.what() } } }
            };
        }
    }
} // namespace viscore::datachannel
