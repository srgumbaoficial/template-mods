#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>

#include <set>
#include <vector>
#include <string>
#include <cmath>

using namespace geode::prelude;

namespace NeonAutoDecorate {

    constexpr float GRID_SIZE = 30.f;
    constexpr int BLOCK_ID = 211;
    constexpr int GLOW_ID = 1888;
    constexpr int DARK_CHANNEL = 10;
    constexpr int NEON_CHANNEL = 11;
    constexpr float NEON_SCALE = 1.25f;
    constexpr size_t MAX_CELLS = 1500;

    using Cell = std::pair<int, int>;

    static bool contains(std::set<Cell> const& cells, int x, int y) {
        return cells.find({x, y}) != cells.end();
    }

    static bool isOuterEdge(std::set<Cell> const& cells, int x, int y) {
        return
            !contains(cells, x + 1, y) ||
            !contains(cells, x - 1, y) ||
            !contains(cells, x, y + 1) ||
            !contains(cells, x, y - 1);
    }

    static void appendObj(std::string& data, int id, float x, float y, float scale, int colorChannel, int zOrder) {
        data += fmt::format(
            "1,{},2,{:.2f},3,{:.2f},32,{:.2f},21,{},25,{};",
            id, x, y, scale, colorChannel, zOrder
        );
    }

    static std::string generate(std::set<Cell> const& cells, float anchorX, float anchorY) {
        std::string data;

        for (auto const& cell : cells) {
            int gx = cell.first;
            int gy = cell.second;

            float x = anchorX + gx * GRID_SIZE;
            float y = anchorY + gy * GRID_SIZE;

            if (isOuterEdge(cells, gx, gy)) {
                appendObj(data, BLOCK_ID, x, y, NEON_SCALE, NEON_CHANNEL, 1);
                appendObj(data, GLOW_ID, x, y, 1.1f, NEON_CHANNEL, 3);
            }

            appendObj(data, BLOCK_ID, x, y, 1.0f, DARK_CHANNEL, 2);
        }

        return data;
    }
}

class $modify(NeonAutoDecorateEditorUI, EditorUI) {

    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer))
            return false;

        auto label = CCLabelBMFont::create("ND", "bigFont.fnt");
        auto spr = CircleButtonSprite::create(
            label,
            CircleBaseColor::Cyan,
            CircleBaseSize::Small
        );

        auto button = CCMenuItemSpriteExtra::create(
            spr,
            this,
            menu_selector(NeonAutoDecorateEditorUI::onNeonDecorate)
        );
        button->setID("neon-auto-decorate-button"_spr);

        auto menu = CCMenu::create();
        menu->setID("neon-auto-decorate-menu"_spr);
        menu->setContentSize({0, 0});
        menu->addChild(button);
        this->addChild(menu);

        auto winSize = CCDirector::get()->getWinSize();
        CCPoint pos = ccp(95.f, winSize.height / 2 + 75.f);

        if (auto playback = this->getChildByID("playback-menu")) {
            if (auto music = playback->getChildByID("music-playback-button")) {
                auto world = playback->convertToWorldSpace(music->getPosition());
                pos = ccp(world.x + music->getScaledContentWidth() / 2 + 32.f, world.y);
            }
        }

        menu->setPosition(pos);
        return true;
    }

    void onNeonDecorate(CCObject*) {
        auto selected = this->getSelectedObjects();

        if (!selected || selected->count() == 0) {
            FLAlertLayer::create(
                "Neon Auto-Decorate",
                "Selecciona primero los bloques que quieres decorar.",
                "OK"
            )->show();
            return;
        }

        std::set<NeonAutoDecorate::Cell> cells;
        GameObject* firstObject = nullptr;

        for (unsigned int i = 0; i < selected->count(); i++) {
            auto object = typeinfo_cast<GameObject*>(selected->objectAtIndex(i));
            if (object) {
                firstObject = object;
                break;
            }
        }

        if (!firstObject) return;

        float anchorX = firstObject->getPositionX();
        float anchorY = firstObject->getPositionY();

        for (unsigned int i = 0; i < selected->count(); i++) {
            auto object = typeinfo_cast<GameObject*>(selected->objectAtIndex(i));
            if (!object) continue;

            int gx = static_cast<int>(std::round((object->getPositionX() - anchorX) / NeonAutoDecorate::GRID_SIZE));
            int gy = static_cast<int>(std::round((object->getPositionY() - anchorY) / NeonAutoDecorate::GRID_SIZE));
            cells.insert({gx, gy});
        }

        if (cells.empty()) return;

        if (cells.size() > NeonAutoDecorate::MAX_CELLS) {
            FLAlertLayer::create(
                "Neon Auto-Decorate",
                "La seleccion es demasiado grande (maximo 1500 bloques).",
                "OK"
            )->show();
            return;
        }

        auto data = NeonAutoDecorate::generate(cells, anchorX, anchorY);
        if (data.empty()) return;

        auto created = m_editorLayer->createObjectsFromString(data, true);
        if (!created) return;

        this->selectObjects(created, true);

        FLAlertLayer::create(
            "Neon Auto-Decorate",
            fmt::format(
                "Decoracion generada ({} celdas).\n"
                "Pon el Canal 10 en Negro y el Canal 11 en Azul Neon (Blending).",
                cells.size()
            ),
            "OK"
        )->show();
    }
};
