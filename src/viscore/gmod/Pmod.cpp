#include "Pmod.h"

#include <dnv/vista/sdk/core/GmodNode.h>
#include <dnv/vista/sdk/core/GmodPath.h>
#include <dnv/vista/sdk/core/LocalId.h>

#include <algorithm>
#include <unordered_map>
#include <utility>

namespace viscore::gmod
{
    using dnv::vista::sdk::GmodNode;
    using dnv::vista::sdk::GmodPath;
    using dnv::vista::sdk::LocalId;

    Pmod::Pmod(
        dnv::vista::sdk::VisVersion visVersion,
        std::deque<std::unique_ptr<PmodNode>> nodes,
        dnv::vista::sdk::PerfectHashMap<PmodNode*> nodeMap)
        : m_visVersion{ visVersion },
          m_nodes{ std::move(nodes) },
          m_nodeMap{ std::move(nodeMap) }
    {}

    dnv::vista::sdk::VisVersion Pmod::visVersion() const noexcept
    {
        return m_visVersion;
    }

    const PmodNode& Pmod::rootNode() const noexcept
    {
        return *m_nodes.front();
    }

    std::size_t Pmod::numNodes() const noexcept
    {
        return m_nodes.size();
    }

    std::size_t Pmod::maxDepth() const noexcept
    {
        std::size_t maxDepth{ 0 };
        for (const auto& node : m_nodes)
        {
            maxDepth = std::max(maxDepth, node->depth());
        }
        return maxDepth;
    }

    const PmodNode* Pmod::nodeByPath(const GmodPath& path) const
    {
        const auto* found{ m_nodeMap.find(path.toFullPathString()) };
        return found != nullptr ? *found : nullptr;
    }

    std::vector<const PmodNode*> Pmod::nodesByCode(const std::string& code) const
    {
        std::vector<const PmodNode*> result;
        for (const auto& node : m_nodes)
        {
            if (node->node().code() == code)
            {
                result.push_back(node.get());
            }
        }
        return result;
    }

    PmodBuildResult Pmod::createFromPaths(dnv::vista::sdk::VisVersion visVersion, const std::vector<GmodPath>& paths)
    {
        if (paths.empty())
        {
            return { std::nullopt,
                     dnv::vista::sdk::ParsingErrors{
                         { { std::string{ PmodBuildErrorType::EMPTY_INPUT }, "No paths were provided" } } } };
        }

        std::deque<std::unique_ptr<PmodNode>> nodes;
        std::unordered_map<std::string, PmodNode*> nodeByPathString;

        for (const auto& path : paths)
        {
            std::string pathString;

            for (const auto [depth, node] : path.fullPath())
            {
                if (!pathString.empty())
                {
                    pathString += '/';
                }
                pathString += node.toString();

                if (nodeByPathString.contains(pathString))
                {
                    continue;
                }

                nodes.push_back(std::unique_ptr<PmodNode>{ new PmodNode{ node, depth, pathString } });
                auto* pmodNode{ nodes.back().get() };
                nodeByPathString.emplace(pathString, pmodNode);

                if (depth > 0)
                {
                    const auto parentPathString{ pathString.substr(0, pathString.find_last_of('/')) };
                    auto* parentNode{ nodeByPathString.at(parentPathString) };
                    pmodNode->setParent(parentNode);
                    parentNode->addChild(pmodNode);
                }
            }
        }

        std::vector<std::pair<std::string, PmodNode*>> nodeMapItems;
        nodeMapItems.reserve(nodeByPathString.size());
        for (auto& [key, value] : nodeByPathString)
        {
            nodeMapItems.emplace_back(key, value);
        }

        return {
            Pmod{ visVersion, std::move(nodes), dnv::vista::sdk::PerfectHashMap<PmodNode*>{ std::move(nodeMapItems) } },
            dnv::vista::sdk::ParsingErrors{ {} }
        };
    }

    PmodBuildResult Pmod::createFromLocalIds(
        dnv::vista::sdk::VisVersion visVersion, const std::vector<LocalId>& localIds)
    {
        if (localIds.empty())
        {
            return { std::nullopt,
                     dnv::vista::sdk::ParsingErrors{
                         { { std::string{ PmodBuildErrorType::EMPTY_INPUT }, "No LocalIds were provided" } } } };
        }

        std::vector<GmodPath> paths;
        paths.reserve(localIds.size() * 2);

        for (const auto& localId : localIds)
        {
            paths.push_back(localId.primaryItem());
            if (localId.secondaryItem().has_value())
            {
                paths.push_back(*localId.secondaryItem());
            }
        }

        return createFromPaths(visVersion, paths);
    }
} // namespace viscore::gmod
