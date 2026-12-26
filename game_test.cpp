#include "player.cpp"
#include <cassert>
#include <iostream>
int main() {
    using namespace beacon;
    State s;
    s.tick(10, 0, 0);
    assert(s.elapsed == 0);
    s.paused = true;
    s.tick(10, 1, 1);
    assert(s.elapsed == 0 && s.distance == 12);
    s.paused = false;
    // Steer using the same two axes as the window. No teleporting.
    for (int i = 0; i <= s.cfg.count; i++) {
        V goal = i == s.cfg.count ? V{0, 0, 5.6} : s.target(i);
        for (int step = 0; step < 1200; step++) {
            double turn = remainder(atan2(goal.x, goal.z) - s.angle, tau);
            double advance = s.distance - hypot(goal.x, goal.z);
            s.tick(1. / 60,
                   abs(turn) < .01 ? 0
                   : turn > 0      ? 1
                                   : -1,
                   abs(advance) < .08 ? 0
                   : advance > 0      ? 1
                                      : -1);
            if (s.win || s.score > i)
                break;
        }
        assert(s.score > i || s.win);
    }
    assert(s.win && !s.lost && s.score == s.cfg.count);
    std::cout << "PASS: objective complete in " << s.elapsed << " simulated seconds\n";
    s = State{};
    for (int i = 0; i < 620; i++)
        s.tick(.1, 0, -1);
    assert(s.lost && !s.win && s.distance == 12.5);
}
