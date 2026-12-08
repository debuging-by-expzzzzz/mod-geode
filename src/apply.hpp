#pragma once
#include "styles.hpp"
#include "scatter.hpp"

namespace {

int clearDeco(LevelEditorLayer* lel) {
    std::vector<GameObject*> old;
    for (auto o : CCArrayExt<GameObject*>(lel->m_objects)) {
        if (o->m_zOrder == TAG_Z) old.push_back(o);
    }
    for (auto o : old) lel->removeObject(o, false);
    return (int)old.size();
}

void applyStyle(int idx) {
    auto lel = LevelEditorLayer::get();
    if (!lel) return;

    clearDeco(lel);

    Cells cells;
    for (auto o : CCArrayExt<GameObject*>(lel->m_objects)) {
        if (o->m_zOrder == TAG_Z) continue;
        if (o->m_objectType != GameObjectType::Solid) continue;
        if (std::fmod(std::fabs(o->getRotation()), 90.f) > 0.01f) continue;
        if (std::fabs(o->getScaleX() - 1.f) > 0.01f || std::fabs(o->getScaleY() - 1.f) > 0.01f) continue;
        auto p = o->getPosition();
        cells.insert({(int)std::floor(p.x / CELL), (int)std::floor(p.y / CELL)});
    }
    if (cells.empty()) {
        Notification::create("No blocks to decorate", NotificationIcon::Warning)->show();
        return;
    }

    std::string trig;
    int i = 0;
    for (auto& ch : chansFor(idx)) {
        trig += fmt::format("1,899,2,-30,3,{},36,1,10,0,23,{},7,{},8,{},9,{},35,{},17,{};",
                            15 + 30 * i, ch.id, ch.c.r, ch.c.g, ch.c.b, ch.op, ch.blend ? 1 : 0);
        i++;
    }
    lel->createObjectsFromString(trig, true, true);

    Ctx c{lel};
    switch (idx) {
        default:
        case 0: drawModern(c, cells); break;
        case 1: drawGlow(c, cells); break;
        case 2: drawMinimal(c, cells); break;
        case 3: drawMinimalGlow(c, cells); break;
    }
    scatter(c, cells, idx);

    Notification::create(fmt::format("Decor applied ({} objects)", c.count), NotificationIcon::Success)->show();
}

} // namespace
