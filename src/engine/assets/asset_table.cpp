/*
** EPITECH PROJECT, 2026
** asset_table
** File description:
** single source of truth for asset names, ids and paths
*/

#include "engine/assets/asset_table.hpp"
#include <stdexcept>
#include <utility>

namespace engine {

    asset_table::asset_table(std::vector<asset_entry> entries) : m_entries(std::move(entries))
    {
        for (std::size_t idx = 0; idx < m_entries.size(); ++idx) {
            asset_entry const &entry = m_entries[idx];

            if (entry.name.empty() || entry.path.empty()) {
                throw std::runtime_error("asset name and path must not be empty");
            }
            if (entry.id == PLACEHOLDER_ASSET_ID) {
                throw std::runtime_error("asset id 0 is reserved: " + entry.name);
            }
            if (!m_by_name.emplace(entry.name, idx).second) {
                throw std::runtime_error("duplicate asset name: " + entry.name);
            }
            if (!m_by_id.emplace(entry.id, idx).second) {
                throw std::runtime_error("duplicate asset id: " + std::to_string(entry.id));
            }
        }
    }

    auto asset_table::id_of(std::string const &name) const -> std::uint32_t
    {
        auto const found = m_by_name.find(name);

        return found == m_by_name.end() ? PLACEHOLDER_ASSET_ID : m_entries[found->second].id;
    }

    auto asset_table::find(std::uint32_t asset_id) const -> asset_entry const *
    {
        auto const found = m_by_id.find(asset_id);

        return found == m_by_id.end() ? nullptr : &m_entries[found->second];
    }
}
