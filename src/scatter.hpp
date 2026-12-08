#pragma once
#include "draw.hpp"

namespace {

void scatter(Ctx& c, Cells const& cells, int idx) {
    int minX, maxX, minY, maxY; extents(cells, minX, maxX, minY, maxY);
    float x0 = minX * CELL - 40.f, x1 = (maxX + 1) * CELL + 40.f;
    float yLo = 75.f, yHi = std::max(maxY + 7, 12) * CELL;
    static const int glowSets[3][3] = { {102,104,105}, {106,107,108}, {110,111,112} };

    int k = 0;
    for (float bx = x0; bx < x1; bx += 240.f, k++) {
        float x = bx + rnd(k, 1) * 160.f;
        float y = yLo + rnd(k, 2) * (yHi - yLo);
        float r = 26.f + rnd(k, 3) * 34.f;
        if (has(cells, (int)std::floor(x / CELL), (int)std::floor(y / CELL))) continue;
        int type = (int)(hsh(k, 4) % 4);
        float ph = rnd(k, 5) * 2.f * PI;

        switch (idx) {
            default:
            case 0: // MODERN
                c.disc(x, y, r, (k & 1) ? 105 : 106);
                c.ring(x, y, r * 1.3f, 3.f, 102);
                c.dots(x, y, r * 1.65f, 20, 5.f, 101, ph, k);
                if (type & 1) c.rect(x, y, 11.f, 11.f, 104, 45.f, true);
                if (type == 2) c.disc(x, y, r * 0.5f, (k & 1) ? 106 : 105);
                break;
            case 1: { // GLOW
                int pick = k % 3;
                auto const& g = glowSets[pick];
                c.orb(x, y, r, g[0], g[1], g[2]);
                c.disc(x, y, r * 0.16f, 101);
                if (type <= 1) {
                    c.ring(x, y, r * 1.35f, 2.f, 101);
                    c.dots(x, y, r * 1.75f, 18, 5.f, g[2], ph, k);
                } else if (type == 2) {
                    c.dots(x, y, r * 1.25f, 14, 6.f, 101, ph, k);
                    c.dots(x, y, r * 1.65f, 22, 4.f, g[2], ph + 0.4f, k + 7);
                } else {
                    c.ring(x, y, r * 1.2f, 3.f, g[2]);
                    c.ring(x, y, r * 1.6f, 2.f, g[1]);
                }
                break;
            }
            case 2: // MINIMALISM
                c.ring(x, y, r * 1.5f, 2.f, 101);
                if (type < 2) c.disc(x, y, r * 0.7f, 102);
                if (type == 3) c.dots(x, y, r * 2.0f, 12, 3.f, 101, ph, k);
                break;
            case 3: // MINIMAL + GLOW
                c.orb(x, y, r * 0.7f, 102, 104, 114);
                c.ring(x, y, r * 1.1f, 2.f, 101);
                if (type == 2) c.dots(x, y, r * 1.5f, 12, 3.f, 101, ph, k);
                break;
        }
    }

    int j = 0;
    for (float x = x0; x < x1; x += 80.f, j++) {
        float px = x + rnd(j, 11) * 70.f;
        float py = yLo + rnd(j, 12) * (yHi - yLo);
        if (has(cells, (int)std::floor(px / CELL), (int)std::floor(py / CELL))) continue;
        float s = 2.f + rnd(j, 13) * 3.f;
        int ch = 101;
        if (idx == 0) ch = (j & 1) ? 102 : 101;
        else if (idx == 1) ch = (j & 1) ? 101 : 105;
        else if (idx == 3) ch = (j & 1) ? 101 : 114;
        c.rect(px, py, s, s, ch, 45.f, true);
    }
}

} // namespace
