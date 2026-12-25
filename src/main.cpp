#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/Notification.hpp>
#include "layout.hpp"
#include "prompt.hpp"
#include "analyze.hpp"

using namespace geode::prelude;

class PromptPopup : public geode::Popup {
protected:
    EditorUI* m_ui = nullptr;
    TextInput* m_input = nullptr;

    bool init(EditorUI* ui) {
        if (!Popup::init(360.f, 170.f)) return false;
        m_ui = ui;
        this->setTitle("Auto Layout");

        m_input = TextInput::create(320.f, "extreme demon only wave 40 sec");
        m_input->setCommonFilter(CommonFilter::Any);
        m_input->setMaxCharCount(120);
        m_mainLayer->addChildAtPosition(m_input, Anchor::Center, ccp(0.f, 8.f));

        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Create", "bigFont.fnt", "GJ_button_01.png", .8f),
            this, menu_selector(PromptPopup::onCreate)
        );
        m_buttonMenu->addChildAtPosition(button, Anchor::Bottom, ccp(0.f, 30.f));
        return true;
    }

    void onCreate(CCObject*);

public:
    static PromptPopup* create(EditorUI* ui) {
        auto ret = new PromptPopup();
        if (ret->init(ui)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

// подходит ли рейтовый уровень под выбранную сложность
static bool matches(GJGameLevel* level, int diff) {
    int stars = level->m_stars.value();
    if (diff == 1) return stars == 2;
    if (diff == 2) return stars == 3;
    if (diff == 3) return stars == 4 || stars == 5;
    if (diff == 4) return stars == 6 || stars == 7;
    if (diff == 5) return stars == 8 || stars == 9;
    if (stars != 10) return false;
    int d = level->m_demonDifficulty; // 3 easy, 4 medium, 0 hard, 5 insane, 6 extreme
    int want = diff == 6 ? 3 : diff == 7 ? 4 : diff == 8 ? 0 : diff == 9 ? 5 : 6;
    return d == want;
}

// разбираем скачанные рейтовые уровни нужной сложности (не больше 30)
static Stats analyzeSaved(int diff) {
    Stats st;
    CCDictElement* element = nullptr;
    CCDICT_FOREACH(GameLevelManager::get()->m_onlineLevels, element) {
        auto level = static_cast<GJGameLevel*>(element->getObject());
        if (st.levels >= 30) break;
        if (!level || level->m_levelString.empty() || !matches(level, diff)) continue;
        auto data = ZipUtils::decompressString(level->m_levelString, false, 0);
        analyzeLevel(std::string(data.c_str()), st);
    }
    return st;
}

static void buildLayout(EditorUI* ui, std::string const& prompt) {
    auto mod = Mod::get();
    Config base;
    base.length = static_cast<int>(mod->getSettingValue<int64_t>("length"));
    base.bpm = static_cast<int>(mod->getSettingValue<int64_t>("bpm"));
    base.difficulty = static_cast<int>(mod->getSettingValue<int64_t>("difficulty"));
    base.height = static_cast<int>(mod->getSettingValue<int64_t>("height"));
    base.wave = mod->getSettingValue<bool>("wave");
    Config c = parsePrompt(prompt, base);

    float last = 0.f;
    for (auto obj : CCArrayExt<GameObject*>(ui->m_editorLayer->m_objects)) {
        last = std::max(last, obj->getPositionX());
    }
    double startX = std::max(last + 300.f, 465.f);
    startX = std::floor(startX / 30.0) * 30.0 + 15.0;

    // триллион вариантов: seed от 1 до 1 000 000 000 000
    std::random_device rd;
    std::mt19937_64 mix((static_cast<std::uint64_t>(rd()) << 32) ^ rd());
    std::uint64_t seed = c.seed ? c.seed : 1 + mix() % 1000000000000ULL;
    LayoutGen gen(startX, c.difficulty, seed);
    gen.height = c.height;
    gen.offset = c.offset / 1000.0;
    gen.wave = c.wave;
    gen.cube = c.cube;
    gen.spikes = c.spikes;
    gen.orbs = c.orbs;
    gen.pads = c.pads;
    gen.platforms = c.platforms;

    Stats st = analyzeSaved(c.difficulty);
    if (st.ok()) {
        gen.info.maxSpikes = std::clamp(Stats::pick(st.groups, 0.9), 1, 3);
        gen.info.minSpikes = std::clamp(Stats::pick(st.groups, 0.5), 1, gen.info.maxSpikes);
        gen.info.rest = std::clamp(Stats::pick(st.gaps, 0.4), 2, 6);
    }

    // одна вставка = один шаг отмены
    ui->pasteObjects(gen.generate(c.length, c.bpm), false, false);

    Notification::create(fmt::format(
        "{} | {} sec | {} | seed {} | levels {}",
        levelInfo(c.difficulty).name, c.length,
        c.wave ? (c.cube ? "cube+wave" : "wave") : "cube", seed,
        st.ok() ? st.levels : 0
    ), NotificationIcon::None, 5.f)->show();
}

void PromptPopup::onCreate(CCObject*) {
    buildLayout(m_ui, m_input->getString());
    this->onClose(nullptr);
}

class $modify(AutoLayoutUI, EditorUI) {
    bool init(LevelEditorLayer* editor) {
        if (!EditorUI::init(editor)) return false;

        auto sprite = ButtonSprite::create("Layout", "bigFont.fnt", "GJ_button_02.png", .8f);
        sprite->setScale(.55f);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(AutoLayoutUI::onLayout)
        );
        button->setID("layout-button"_spr);

        // своё меню слева сверху, чтобы не накладываться на чужие кнопки
        auto menu = CCMenu::create();
        menu->setID("layout-menu"_spr);
        auto size = CCDirector::get()->getWinSize();
        menu->setPosition({ 90.f, size.height - 60.f });
        menu->addChild(button);
        this->addChild(menu, 10);
        return true;
    }

    void onLayout(CCObject*) {
        PromptPopup::create(this)->show();
    }
};
