/*
** EPITECH PROJECT, 2026
** metrics
** File description:
** lightweight profiler: named timing series over a sliding window
*/

#ifndef METRICS_HPP_
    #define METRICS_HPP_

    #pragma once
    #include <chrono>
    #include <cstddef>
    #include <map>
    #include <string>
    #include <vector>

    namespace engine {

        constexpr std::size_t DEFAULT_METRICS_WINDOW = 120; // échantillons gardés par série

        //? Statistiques d'une série sur la fenêtre glissante. Durées en SECONDES.
        struct sample_stats {
            double last = 0.;
            double average = 0.;
            double min = 0.;
            double max = 0.;
            std::size_t count = 0; // échantillons dans la fenêtre
        };

        //? Séries de durées nommées ("tick", "frame", "physics"...). Mono-thread :
        //? une instance par thread (par room côté serveur), jamais partagée.
        class metrics {
            public:
                explicit metrics(std::size_t window = DEFAULT_METRICS_WINDOW);

                void record(std::string const &name, double seconds);
                [[nodiscard]] auto stats(std::string const &name) const -> sample_stats;
                //? 1 / moyenne de la série (0 si inconnue). Série "frame" = FPS.
                [[nodiscard]] auto rate(std::string const &name) const -> double;
                [[nodiscard]] auto names() const -> std::vector<std::string>;
                //? Une ligne par série, triées par nom : "tick: avg 0.42 ms, min ..., max ... (120)".
                [[nodiscard]] auto report() const -> std::string;
                void clear();

            private:
                struct series {
                    std::vector<double> ring;
                    std::size_t next = 0;
                    double last = 0.;
                };
                std::size_t m_window;
                std::map<std::string, series> m_series;
        };

        //? Mesure sa propre durée de vie et l'enregistre (RAII) :
        //?   { engine::scoped_timer t(m, "tick"); run_tick(); }
        class scoped_timer {
            public:
                scoped_timer(metrics &target, std::string name);
                ~scoped_timer();
                scoped_timer(scoped_timer const &) = delete;
                auto operator=(scoped_timer const &) -> scoped_timer & = delete;
                scoped_timer(scoped_timer &&) = delete;
                auto operator=(scoped_timer &&) -> scoped_timer & = delete;

            private:
                metrics &m_target;
                std::string m_name;
                std::chrono::steady_clock::time_point m_start;
        };
    }

#endif /* !METRICS_HPP_ */
