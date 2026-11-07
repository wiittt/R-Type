/*
** EPITECH PROJECT, 2026
** metrics
** File description:
** lightweight profiler: named timing series over a sliding window
*/

#include "engine/metrics/metrics.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <numeric>

namespace engine {

    namespace {
        constexpr double MS_PER_SECOND = 1000.;
        constexpr std::size_t REPORT_LINE_SIZE = 160;
    }

    metrics::metrics(std::size_t window) : m_window(std::max<std::size_t>(window, 1)) {}

    void metrics::record(std::string const &name, double seconds)
    {
        series &entry = m_series[name];

        if (entry.ring.size() < m_window) {
            entry.ring.push_back(seconds);
        } else {
            entry.ring[entry.next] = seconds;
            entry.next = (entry.next + 1) % m_window;
        }
        entry.last = seconds;
    }

    auto metrics::stats(std::string const &name) const -> sample_stats
    {
        auto const found = m_series.find(name);

        if (found == m_series.end() || found->second.ring.empty()) {
            return {};
        }
        auto const &ring = found->second.ring;
        auto const [low, high] = std::ranges::minmax(ring);
        return {.last=found->second.last, .average=std::accumulate(ring.begin(), ring.end(), 0.) / static_cast<double>(ring.size()),
            .min=low, .max=high, .count=ring.size()};
    }

    auto metrics::rate(std::string const &name) const -> double
    {
        double const average = stats(name).average;

        return average > 0. ? 1. / average : 0.;
    }

    auto metrics::names() const -> std::vector<std::string>
    {
        std::vector<std::string> out;

        out.reserve(m_series.size());
        for (auto const &entry : m_series) {
            out.push_back(entry.first);
        }
        return out;
    }

    auto metrics::report() const -> std::string
    {
        std::string out;
        std::array<char, REPORT_LINE_SIZE> line{};

        for (auto const &entry : m_series) {
            sample_stats const sts = stats(entry.first);
            std::snprintf(line.data(), line.size(), "%s: avg %.3f ms, min %.3f, max %.3f (%zu)\n",
                entry.first.c_str(), sts.average * MS_PER_SECOND, sts.min * MS_PER_SECOND, sts.max * MS_PER_SECOND, sts.count);
            out += line.data();
        }
        return out;
    }

    void metrics::clear() { m_series.clear(); }

    scoped_timer::scoped_timer(metrics &target, std::string name)
        : m_target(target), m_name(std::move(name)), m_start(std::chrono::steady_clock::now()) {}

    scoped_timer::~scoped_timer()
    {
        try {
            std::chrono::duration<double> const elapsed = std::chrono::steady_clock::now() - m_start;
            m_target.record(m_name, elapsed.count());
        } catch (...) {
            //? Un destructeur ne doit pas lancer : on perd cet échantillon.
        }
    }
}
