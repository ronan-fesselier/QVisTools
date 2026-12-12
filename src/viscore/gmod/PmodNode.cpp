#include "PmodNode.h"

#include <utility>

namespace viscore::gmod
{
    PmodNode::PmodNode(dnv::vista::sdk::GmodNode node, std::size_t depth, std::string pathString)
        : m_node{ std::move(node) },
          m_depth{ depth },
          m_pathString{ std::move(pathString) }
    {}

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
