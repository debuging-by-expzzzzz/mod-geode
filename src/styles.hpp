#pragma once
#include "draw.hpp"

namespace {

void drawModern(Ctx& c, Cells const& cells) {
    {
        std::vector<std::pair<int,int>> pts;
        for (auto& p : cells) pts.push_back({p.second, p.first});
        for (auto& r : mergeRuns(pts)) {
            float cx = r[1] * CELL + r[2] * CELL / 2.f;
            float cy = r[0] * CELL + CELL / 2.f;
            c.rect(cx, cy, r[2] * CELL - 9.f, CELL - 6.f, 103);
        }
    }
    outline(c, cells, 3.f, 101, 14);
    outline(c, cells, 4.f, 102, 1);

    for (auto& p : cells) {
        float x = p.first * CELL + CELL / 2.f;
        float y = p.second * CELL + CELL / 2.f;
        if (!has(cells, p.first, p.second + 1)) {
            float ty = p.second * CELL + CELL - 9.f;
            c.rect(x - 7.f, ty, 12.f, 4.f, 101);
            c.rect(x + 8.f, ty, 5.f, 4.f, 101);
        }
        bool mid = has(cells, p.first - 1, p.second) && has(cells, p.first + 1, p.second);
        if (mid && ((p.first * 7 + p.second * 13) % 5) == 0) {
            c.rect(x, y - 1.f, 11.f, 11.f, 104, 45.f);
        }
        bool t = !has(cells, p.first, p.second + 1);
        if (t && !has(cells, p.first + 1, p.second)) c.rect(x + 11.f, y + 11.f, 6.f, 6.f, 102);
        if (t && !has(cells, p.first - 1, p.second)) c.rect(x - 11.f, y + 11.f, 6.f, 6.f, 102);
    }
}

void drawGlow(Ctx& c, Cells const& cells) {
    outline(c, cells, 22.f, 102, 13, -7.f);
    outline(c, cells, 14.f, 104, 13, -3.f);
    outline(c, cells, 8.f,  105, 13, 0.f);
    outline(c, cells, 22.f, 106, 2, -7.f);
    outline(c, cells, 14.f, 107, 2, -3.f);
    outline(c, cells, 8.f,  108, 2, 0.f);
    for (int k = 0; k < 3; k++) {
        outline(c, cells, 5.f, 110 + k, 1, 3.f + k * 5.f);
        outline(c, cells, 5.f, 110 + k, 2, 3.f + k * 5.f);
    }
    outline(c, cells, 3.f, 101, 15);
    sparks(c, cells, 8.f, 24.f);
    beams(c, cells, 113);
}

void drawMinimal(Ctx& c, Cells const& cells) {
    int minX, maxX, minY, maxY; extents(cells, minX, maxX, minY, maxY);
    float midY = (minY + maxY) / 2.f;

    if (maxY - minY >= 3) {
        for (auto& r : edgeRuns(cells, 0, 1, true)) {
            if ((float)r[0] < midY) continue;
            float y = r[0] * CELL + CELL;
            float h = std::min((maxY + 8) * CELL - y, 360.f);
            if (h < 12.f) continue;
            float cx = r[1] * CELL + r[2] * CELL / 2.f;
            c.rect(cx, y + h / 2.f, 16.f, h, 102, 0.f, true);
        }
        for (auto& r : edgeRuns(cells, 0, -1, true)) {
            if ((float)r[0] >= midY) continue;
            float y = r[0] * CELL;
            if (y < 12.f) continue;
            float cx = r[1] * CELL + r[2] * CELL / 2.f;
            c.rect(cx, y / 2.f, 16.f, y, 102, 0.f, true);
        }
    }
    for (auto& r : edgeRuns(cells, 0, -1, true)) {
        float len = (float)r[2];
        c.rect(r[1] * CELL + len * CELL / 2.f, r[0] * CELL - 4.f, len * CELL, 8.f, 103, 0.f, true);
    }
    outline(c, cells, 2.f, 101, 2);
    for (auto& r : edgeRuns(cells, 0, 1, true)) {
        c.rect(r[1] * CELL + 20.f, r[0] * CELL + CELL - 8.f, 14.f, 2.f, 101);
    }
}

void drawMinimalGlow(Ctx& c, Cells const& cells) {
    outline(c, cells, 16.f, 102, 15, -5.f);
    outline(c, cells, 9.f,  104, 15, -2.f);
    outline(c, cells, 2.f,  101, 15);
    sparks(c, cells, 6.f, 16.f);
}

} // namespace
