#include "pacing.hpp"
#include <cassert>
#include <cstdio>

using menu::MenuPacer;
using namespace std::chrono;

int main() {
    using menu::parseMenuFps;
    static_assert(parseMenuFps(L"0") == 0);
    static_assert(parseMenuFps(L"72") == 72);
    static_assert(parseMenuFps(L"600") == 600);
    static_assert(parseMenuFps(L"1000") == 1000);
    static_assert(!parseMenuFps(L"1001"));
    static_assert(!parseMenuFps(L""));
    static_assert(!parseMenuFps(L"-1"));
    static_assert(!parseMenuFps(L"72fps"));
    static_assert(!parseMenuFps(L"9999999999999999999"));
    const MenuPacer::Time start{};
    MenuPacer off;
    for (unsigned i = 0; i < 10000; ++i)
        assert(!off.flip(start + milliseconds(i)));
    assert(!off.reset());

    for (const unsigned fps : {1u, 24u, 30u, 36u, 60u, 72u, 120u, 144u, 165u, 240u, 600u, 1000u}) {
        MenuPacer p(fps);
        const auto period = ceil<MenuPacer::Clock::duration>(duration<double>(1.0 / fps));
        assert(!p.flip(start));
        // Render quickly, oversleep every frame a little, and verify that
        // latency does not build up in the absolute deadline schedule.
        auto actual = start;
        for (unsigned frame = 1; frame <= 10000; ++frame) {
            const auto deadline = p.flip(actual + period / 4);
            assert(deadline == start + period * frame);
            actual = *deadline + period / 20;
        }
        // A stall must not cause catch-up bursts.
        const auto afterStall = actual + period * 8;
        assert(!p.flip(afterStall));
        assert(p.flip(afterStall + period / 4) == afterStall + period);
        // Resume from a clean schedule on the next menu visit.
        assert(p.reset());
        assert(!p.flip(start));
        assert(p.flip(start + period / 4) == start + period);
    }
    std::puts("PASS strict configuration parsing, uncapped behavior, 120,000 scheduled frames, stalls and reset");
}
