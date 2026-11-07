/*
** EPITECH PROJECT, 2026
** asset_table
** File description:
** single source of truth for asset names, ids and paths (server and client)
*/

#ifndef ASSET_TABLE_HPP_
    #define ASSET_TABLE_HPP_

    #pragma once
    #include <cstddef>
    #include <cstdint>
    #include <map>
    #include <string>
    #include <vector>

    namespace engine {

        constexpr std::uint32_t PLACEHOLDER_ASSET_ID = 0; // id réservé : texture par défaut

        struct asset_entry {
            std::string name;
            std::uint32_t id = PLACEHOLDER_ASSET_ID;
            std::string path;
        };

        //? Table nom <-> id <-> chemin, remplie depuis la section "assets" de la config.
        //? Le serveur n'utilise que les ids ; seul le client charge les fichiers.
        class asset_table {
            public:
                asset_table() = default;
                //? Lève std::runtime_error : nom/chemin vide, id 0, nom ou id en double.
                explicit asset_table(std::vector<asset_entry> entries);

                //? PLACEHOLDER_ASSET_ID si le nom est inconnu (jamais de crash).
                [[nodiscard]] auto id_of(std::string const &name) const -> std::uint32_t;
                //? nullptr si l'id est inconnu (le client dessine alors le placeholder).
                [[nodiscard]] auto find(std::uint32_t asset_id) const -> asset_entry const *;
                [[nodiscard]] auto entries() const -> std::vector<asset_entry> const & { return m_entries; }

            private:
                std::vector<asset_entry> m_entries;
                std::map<std::string, std::size_t> m_by_name;
                std::map<std::uint32_t, std::size_t> m_by_id;
        };
    }

#endif /* !ASSET_TABLE_HPP_ */
