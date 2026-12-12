#pragma once

#include <dnv/vista/sdk/core/GmodNode.h>

#include <cstddef>
#include <string>
#include <vector>

namespace viscore::gmod
{
    class Pmod;

    class PmodNode final
    {
        friend class Pmod;

    private:
        PmodNode(dnv::vista::sdk::GmodNode node, std::size_t depth, std::string pathString);

    public:
        PmodNode(const PmodNode&) = delete;
        PmodNode& operator=(const PmodNode&) = delete;
        PmodNode(PmodNode&&) = delete;
        PmodNode& operator=(PmodNode&&) = delete;

        [[nodiscard]] const dnv::vista::sdk::GmodNode& node() const noexcept { return m_node; }
        [[nodiscard]] std::size_t depth() const noexcept;

        [[nodiscard]] const std::string& pathString() const noexcept;

        [[nodiscard]] const std::vector<PmodNode*>& children() const noexcept;

        [[nodiscard]] PmodNode* parent() const noexcept;

    private:
        void addChild(PmodNode* child);
        void setParent(PmodNode* parent);

        dnv::vista::sdk::GmodNode m_node;
        std::size_t m_depth;
        std::string m_pathString;
        std::vector<PmodNode*> m_children;
        PmodNode* m_parent{ nullptr };
    };
} // namespace viscore::gmod
