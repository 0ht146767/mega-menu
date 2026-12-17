#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>

using namespace geode::prelude;

static bool isOn(char const* key) {
    return Mod::get()->getSavedValue<bool>(key);
}

class ModMenu : public geode::Popup {
protected:
    void addToggle(char const* text, char const* key, float y) {
        auto toggle = CCMenuItemExt::createTogglerWithStandardSprites(
            0.7f, [key](CCMenuItemToggler* t) {
                // isToggled() still holds the old state here
                Mod::get()->setSavedValue<bool>(key, !t->isToggled());
            });
        toggle->toggle(isOn(key));
        toggle->setPosition({40.f, y});
        m_buttonMenu->addChild(toggle);

        auto label = CCLabelBMFont::create(text, "bigFont.fnt");
        label->setAnchorPoint({0.f, 0.5f});
        label->setScale(0.45f);
        label->setPosition({65.f, y});
        m_mainLayer->addChild(label);
    }

    bool init() {
        if (!Popup::init(300.f, 220.f)) return false;
        this->setTitle("MEGA MENU", "goldFont.fnt");

        addToggle("Noclip (practice)", "noclip", 160.f);
        addToggle("Slow-mo (practice)", "slowmo", 125.f);
        addToggle("Rainbow icon", "rainbow", 90.f);
        addToggle("Status display", "status", 55.f);
        return true;
    }

public:
    static ModMenu* create() {
        auto menu = new ModMenu;
        if (menu->init()) {
            menu->autorelease();
            return menu;
        }
        delete menu;
        return nullptr;
    }
};

class $modify(MenuPause, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto side = this->getChildByID("right-button-menu");
        if (!side) return;

        auto button = CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create("MOD"),
            [](CCMenuItemSpriteExtra*) { ModMenu::create()->show(); });
        side->addChild(button);
        side->updateLayout();
    }
};

class $modify(MenuPlay, PlayLayer) {
    struct Fields {
        GameObject* antiCheat = nullptr;
        CCLabelBMFont* status = nullptr;
        float hue = 0.f;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;

        auto label = CCLabelBMFont::create("", "chatFont.fnt");
        label->setAnchorPoint({0.f, 0.f});
        label->setPosition({5.f, 5.f});
        this->addChild(label, 1000);
        m_fields->status = label;
        return true;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        if (isOn("rainbow") && m_player1) {
            float h = m_fields->hue += dt * 3.f;
            auto wave = [h](float shift) {
                return static_cast<GLubyte>(127 + 127 * std::sin(h + shift));
            };
            ccColor3B color = {wave(0.f), wave(2.1f), wave(4.2f)};
            m_player1->setColor(color);
            if (m_player2) m_player2->setColor(color);
        }

        if (auto label = m_fields->status) {
            std::string text;
            if (isOn("status")) {
                text = m_isPracticeMode ? "PRACTICE" : "NORMAL";
                if (m_isPracticeMode && isOn("noclip")) text += " | NOCLIP";
                if (m_isPracticeMode && isOn("slowmo")) text += " | SLOW-MO";
            }
            label->setString(text.c_str());
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        // The first call is the game's anticheat object, so let it through
        if (!m_fields->antiCheat) m_fields->antiCheat = object;

        if (isOn("noclip") && m_isPracticeMode && object != m_fields->antiCheat) {
            return;
        }
        PlayLayer::destroyPlayer(player, object);
    }
};

class $modify(CCScheduler) {
    void update(float dt) {
        auto play = PlayLayer::get();
        if (play && play->m_isPracticeMode && isOn("slowmo")) dt *= 0.5f;
        CCScheduler::update(dt);
    }
};
