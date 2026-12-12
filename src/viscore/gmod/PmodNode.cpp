#include "PmodNode.h"

#include <dnv/vista/sdk/core/GmodNode.h>

namespace viscore::gmod
{
    PmodNode::PmodNode(const dnv::vista::sdk::GmodNode& node, std::size_t depth, std::string pathString)
        : m_node{ &node },
          m_depth{ depth },
          m_pathString{ std::move(pathString) }
    {}

    const dnv::vista::sdk::GmodNode& PmodNode::node() const noexcept
    {
        return *m_node;
    }

    std::size_t PmodNode::depth() const noexcept
    {
        return m_depth;
    }

    const std::string& PmodNode::pathString() const noexcept
    {
        return m_pathString;
    }

    const std::vector<PmodNode*>& PmodNode::children() const noexcept
    {
        return m_children;
    }

    PmodNode* PmodNode::parent() const noexcept
    {
        return m_parent;
    }

    void PmodNode::addChild(PmodNode* child)
    {
        m_children.push_back(child);
    }

    void PmodNode::setParent(PmodNode* parent)
    {
        m_parent = parent;
    }
} // namespace viscore::gmod
