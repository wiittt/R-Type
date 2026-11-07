# Metrics (profiler)

`engine/metrics/metrics.hpp`. Named timing series over a sliding window (default 120 samples). Durations are in seconds.

| API | Role |
| --- | --- |
| `metrics::record(name, seconds)` | Adds a sample. |
| `metrics::stats(name)` | `last`, `average`, `min`, `max`, `count` over the window. |
| `metrics::rate(name)` | `1 / average` (FPS for a `"frame"` series). |
| `metrics::report()` | One line per series, sorted by name. |
| `engine::scoped_timer` | RAII: records its own lifetime. |

Not thread-safe: use one `metrics` per thread (one per room on the server).

## Usage

```cpp
engine::metrics perf;                       // once

// each tick / frame
{
    engine::scoped_timer timer(perf, "tick");
    run_tick();
}

std::cout << perf.report();                 // e.g. every 5 s
auto fps = perf.rate("frame");              // for the HUD
```

Suggested series: `frame` (client loop), `tick` (server room), `network` (receive + send).
