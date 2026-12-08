#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <cmath>

using namespace geode::prelude;

// --- VENTANA EMERGENTE (MENÚ FACHERO) ---
class MovingGapPopup : public geode::Popup<> {
protected:
    Slider* m_speedSlider = nullptr;
    Slider* m_ampSlider = nullptr;
    CCLabelBMFont* m_speedLabel = nullptr;
    CCLabelBMFont* m_ampLabel = nullptr;

    bool setup() override {
        this->setTitle("Moving Wave Gap");

        auto winSize = m_mainLayer->getContentSize();

        // 1. Botón de Activar / Desactivar (Toggle)
        bool isEnabled = Mod::get()->getSettingValue<bool>("enabled");
        auto toggle = CCMenuItemToggler::createWithStandardSprites(
            this,
            menu_selector(MovingGapPopup::onToggle),
            0.8f
        );
        toggle->toggle(isEnabled);
        toggle->setPosition({ winSize.width / 2 - 60.f, winSize.height - 55.f });

        auto toggleLabel = CCLabelBMFont::create("Activar Mod", "bigFont.fnt");
        toggleLabel->setScale(0.45f);
        toggleLabel->setAnchorPoint({ 0.f, 0.5f });
        toggleLabel->setPosition({ winSize.width / 2 - 35.f, winSize.height - 55.f });
        m_mainLayer->addChild(toggleLabel);

        // 2. Control deslizante de Velocidad
        float currentSpeed = Mod::get()->getSettingValue<double>("speed");
        m_speedLabel = CCLabelBMFont::create(
            fmt::format("Velocidad: {:.1f}", currentSpeed).c_str(),
            "goldFont.fnt"
        );
        m_speedLabel->setScale(0.55f);
        m_speedLabel->setPosition({ winSize.width / 2, winSize.height - 95.f });
        m_mainLayer->addChild(m_speedLabel);

        m_speedSlider = Slider::create(this, menu_selector(MovingGapPopup::onSpeedChanged), 0.8f);
        m_speedSlider->setPosition({ winSize.width / 2, winSize.height - 115.f });
        m_speedSlider->setValue((currentSpeed - 0.1f) / 19.9f);
        m_mainLayer->addChild(m_speedSlider);

        // 3. Control deslizante de Amplitud
        float currentAmp = Mod::get()->getSettingValue<double>("amplitude");
        m_ampLabel = CCLabelBMFont::create(
            fmt::format("Amplitud: {:.1f}", currentAmp).c_str(),
            "goldFont.fnt"
        );
        m_ampLabel->setScale(0.55f);
        m_ampLabel->setPosition({ winSize.width / 2, winSize.height - 150.f });
        m_mainLayer->addChild(m_ampLabel);

        m_ampSlider = Slider::create(this, menu_selector(MovingGapPopup::onAmpChanged), 0.8f);
        m_ampSlider->setPosition({ winSize.width / 2, winSize.height - 170.f });
        m_ampSlider->setValue((currentAmp - 1.0f) / 99.0f);
        m_mainLayer->addChild(m_ampSlider);

        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        menu->addChild(toggle);
        m_mainLayer->addChild(menu);

        return true;
    }

    void onToggle(CCObject* sender) {
        auto toggle = static_cast<CCMenuItemToggler*>(sender);
        Mod::get()->setSettingValue<bool>("enabled", !toggle->isToggled());
    }

    void onSpeedChanged(CCObject* sender) {
        float val = m_speedSlider->getValue() * 19.9f + 0.1f;
        Mod::get()->setSettingValue<double>("speed", val);
        m_speedLabel->setString(fmt::format("Velocidad: {:.1f}", val).c_str());
    }

    void onAmpChanged(CCObject* sender) {
        float val = m_ampSlider->getValue() * 99.0f + 1.0f;
        Mod::get()->setSettingValue<double>("amplitude", val);
        m_ampLabel->setString(fmt::format("Amplitud: {:.1f}", val).c_str());
    }

public:
    static MovingGapPopup* create() {
        auto ret = new MovingGapPopup();
        if (ret && ret->initAnchored(280.f, 210.f, "GJ_square02.png")) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

// --- BOTÓN FLOTANTE Y LÓGICA DEL WAVE ---
class $modify(MovingGapPlayLayer, PlayLayer) {
    struct Fields {
        float m_time = 0.0f;
        float m_lastOffset = 0.0f;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        // Botón flotante con ícono de Wave y fondo brillante
        auto icon = CCSprite::createWithSpriteFrameName("gj_dartBtn_on_001.png");
        if (!icon) icon = CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png");
        
        auto btnSprite = CircleButtonSprite::create(
            icon,
            CircleBaseColor::Cyan,
            CircleBaseSize::Medium
        );
        btnSprite->setScale(0.75f);

        auto floatingBtn = CCMenuItemSpriteExtra::create(
            btnSprite,
            this,
            menu_selector(MovingGapPlayLayer::onOpenMenu)
        );

        auto menu = CCMenu::create();
        menu->setPosition({ 35.f, winSize.height / 2 });
        menu->setZOrder(999);
        menu->addChild(floatingBtn);
        this->addChild(menu);

        return true;
    }

    void onOpenMenu(CCObject*) {
        MovingGapPopup::create()->show();
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        m_fields->m_time = 0.0f;
        m_fields->m_lastOffset = 0.0f;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        if (!Mod::get()->getSettingValue<bool>("enabled")) return;

        int topGroup = Mod::get()->getSettingValue<int64_t>("top-group");
        int bottomGroup = Mod::get()->getSettingValue<int64_t>("bottom-group");
        float speed = Mod::get()->getSettingValue<double>("speed");
        float amplitude = Mod::get()->getSettingValue<double>("amplitude");

        m_fields->m_time += dt * speed;
        float currentOffset = std::sin(m_fields->m_time) * amplitude;
        float deltaY = currentOffset - m_fields->m_lastOffset;
        m_fields->m_lastOffset = currentOffset;

        CCArray* topObjects = this->getGroup(topGroup);
        if (topObjects && topObjects->count() > 0) {
            this->moveObjects(topObjects, 0.0, deltaY, false);
        }

        CCArray* bottomObjects = this->getGroup(bottomGroup);
        if (bottomObjects && bottomObjects->count() > 0) {
            this->moveObjects(bottomObjects, 0.0, -deltaY, false);
        }
    }
};
