#pragma once

#include "PmodNode.h"

#include <dnv/vista/sdk/containers/PerfectHashMap.h>
#include <dnv/vista/sdk/core/ParsingErrors.h>
#include <dnv/vista/sdk/core/VisVersions.h>

#include <cstddef>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace dnv::vista::sdk
{
    class GmodPath;
    class LocalId;
} // namespace dnv::vista::sdk

namespace viscore::gmod
{
    namespace PmodBuildErrorType
    {
        inline constexpr std::string_view EMPTY_INPUT = "EMPTY_INPUT";
    } // namespace PmodBuildErrorType

    class Pmod;
    struct PmodBuildResult;

    class Pmod final
    {
    public:
        Pmod(const Pmod&) = delete;
        Pmod& operator=(const Pmod&) = delete;
        Pmod(Pmod&&) noexcept = default;
        Pmod& operator=(Pmod&&) noexcept = default;

        [[nodiscard]] dnv::vista::sdk::VisVersion visVersion() const noexcept;
        [[nodiscard]] const PmodNode& rootNode() const noexcept;
        [[nodiscard]] std::size_t numNodes() const noexcept;
        [[nodiscard]] std::size_t maxDepth() const noexcept;

        [[nodiscard]] const PmodNode* nodeByPath(const dnv::vista::sdk::GmodPath& path) const;
        [[nodiscard]] std::vector<const PmodNode*> nodesByCode(const std::string& code) const;

        [[nodiscard]] static PmodBuildResult createFromPaths(
            dnv::vista::sdk::VisVersion visVersion, const std::vector<dnv::vista::sdk::GmodPath>& paths);

        [[nodiscard]] static PmodBuildResult createFromLocalIds(
            dnv::vista::sdk::VisVersion visVersion, const std::vector<dnv::vista::sdk::LocalId>& localIds);

    private:
        Pmod(
            dnv::vista::sdk::VisVersion visVersion,
            std::deque<std::unique_ptr<PmodNode>> nodes,
            dnv::vista::sdk::PerfectHashMap<PmodNode*> nodeMap);

        dnv::vista::sdk::VisVersion m_visVersion;
        std::deque<std::unique_ptr<PmodNode>> m_nodes;
        dnv::vista::sdk::PerfectHashMap<PmodNode*> m_nodeMap;
    };

    struct PmodBuildResult
    {
        std::optional<Pmod> pmod;
        dnv::vista::sdk::ParsingErrors errors;
    };
} // namespace viscore::gmod
