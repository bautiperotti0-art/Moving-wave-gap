#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <cmath>

using namespace geode::prelude;

class $modify(MovingGapPlayLayer, PlayLayer) {
    struct Fields {
        float m_time = 0.0f;
        float m_lastOffset = 0.0f;
    };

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
