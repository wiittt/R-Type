/*
** EPITECH PROJECT, 2026
** test_metrics
** File description:
** sliding-window timing series
*/

#include <cmath>
#include <cstdlib>
#include <iostream>
#include "engine/metrics/metrics.hpp"

namespace {
    constexpr int WINDOW_SIZE = 3;
    constexpr int ZERO_WINDOW = 0;
    constexpr int SAMPLE_COUNT = 4;
    constexpr double SAMPLE_1 = 1.;
    constexpr double SAMPLE_2 = 2.;
    constexpr double SAMPLE_3 = 3.;
    constexpr double SAMPLE_4 = 4.;
    constexpr double FRAME_SECONDS = 0.02;
    constexpr double FRAME_RATE_FPS = 50.;
    constexpr double ZERO_VALUE = 0.;
    constexpr double AVERAGE_TICK_MS = 3000.0;
    constexpr double TICK_REPORT_AVG_MS = 3000.000;
    constexpr double TINY_SAMPLE_1 = 1.;
    constexpr double TINY_SAMPLE_2 = 5.;

    int failures = 0;
    void check(bool ok, char const *what) {
        if (!ok) { std::cerr << "FAIL: " << what << "\n"; ++failures; }
    }
    auto near(double a, double b) -> bool { return std::fabs(a - b) < 1e-9; }
}

int main()
{
    engine::metrics m(WINDOW_SIZE);

    auto unknown = m.stats("nope");
    check(unknown.count == 0 && unknown.average == ZERO_VALUE, "unknown series: zeros");
    check(m.rate("nope") == ZERO_VALUE, "unknown series: rate 0");

    for (double v : {SAMPLE_1, SAMPLE_2, SAMPLE_3, SAMPLE_4}) m.record("tick", v);
    auto st = m.stats("tick");
    check(st.count == WINDOW_SIZE, "window: 3 samples kept");
    check(near(st.last, SAMPLE_4) && near(st.average, SAMPLE_3) && near(st.min, SAMPLE_2) && near(st.max, SAMPLE_4),
        "window: last 4, avg 3, min 2, max 4");

    m.record("frame", FRAME_SECONDS);
    check(near(m.rate("frame"), FRAME_RATE_FPS), "rate: 0.02 s => 50 FPS");

    m.record("zero", ZERO_VALUE);
    check(m.rate("zero") == ZERO_VALUE, "rate: average 0 => 0");

    check(m.names().size() == 3 && m.names().front() == "frame", "names sorted");
    auto rep = m.report();
    check(rep.find("tick: avg 3000.000 ms") != std::string::npos, "report: tick line");

    { engine::scoped_timer t(m, "scoped"); }
    auto sc = m.stats("scoped");
    check(sc.count == 1 && sc.last >= ZERO_VALUE, "scoped_timer: one sample recorded");

    engine::metrics tiny(ZERO_WINDOW);
    tiny.record("a", TINY_SAMPLE_1);
    tiny.record("a", TINY_SAMPLE_2);
    check(tiny.stats("a").count == 1 && near(tiny.stats("a").average, TINY_SAMPLE_2), "window 0 clamps to 1");

    m.clear();
    check(m.names().empty(), "clear");

    if (failures == 0) {
        std::cout << "test_metrics: all passed\n";
    }
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
