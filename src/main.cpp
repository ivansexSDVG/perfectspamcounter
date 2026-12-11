#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <cmath>
#include <string>

using namespace geode::prelude;

// "N-frame spam" = one click every N frames  ->  perfect CPS = FPS / N
// e.g. 100 FPS: 2f = 50, 3f = 33.33, 4f = 25, 5f = 20, 6f = 16.67

static std::string fmtCps(double v) {
    std::string s = fmt::format("{:.2f}", v);
    if (s.find('.') != std::string::npos) {
        while (s.back() == '0') s.pop_back();
        if (s.back() == '.') s.pop_back();
    }
    return s;
}

class $modify(PerfectCPSLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* label = nullptr;
        double smoothed = 0.0;
        int lastFps = -1;
        int lastMin = -1;
        int lastMax = -1;
        bool lastShowFps = true;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        if (!Mod::get()->getSettingValue<bool>("enabled")) return true;

        auto label = CCLabelBMFont::create("", "bigFont.fnt");
        label->setID("perfect-cps-label"_spr);
        label->setAnchorPoint({0.f, 1.f});
        label->setAlignment(kCCTextAlignmentLeft);
        m_uiLayer->addChild(label, 100);
        m_fields->label = label;

        this->applyStyle();
        return true;
    }

    void applyStyle() {
        auto label = m_fields->label;
        if (!label) return;
        auto win = CCDirector::get()->getWinSize();
        auto mod = Mod::get();
        label->setScale(static_cast<float>(mod->getSettingValue<double>("scale")));
        label->setOpacity(static_cast<GLubyte>(mod->getSettingValue<int64_t>("opacity")));
        label->setPosition({
            static_cast<float>(mod->getSettingValue<double>("pos-x")),
            win.height - static_cast<float>(mod->getSettingValue<double>("pos-y"))
        });
    }

    int currentFps() {
        auto mod = Mod::get();
        auto dir = CCDirector::get();
        if (mod->getSettingValue<bool>("use-measured-fps")) {
            double dt = dir->getDeltaTime();
            if (dt > 0.0) {
                double inst = 1.0 / dt;
                m_fields->smoothed = m_fields->smoothed == 0.0
                    ? inst
                    : m_fields->smoothed * 0.9 + inst * 0.1;
            }
            return static_cast<int>(std::lround(m_fields->smoothed));
        }
        double interval = dir->getAnimationInterval();
        return interval > 0.0 ? static_cast<int>(std::lround(1.0 / interval)) : 0;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        auto label = m_fields->label;
        if (!label) return;

        auto mod = Mod::get();
        int fps = this->currentFps();
        int minF = static_cast<int>(mod->getSettingValue<int64_t>("min-frames"));
        int maxF = static_cast<int>(mod->getSettingValue<int64_t>("max-frames"));
        bool showFps = mod->getSettingValue<bool>("show-fps");
        if (maxF < minF) maxF = minF;

        // Only rebuild the text when something changed
        if (fps == m_fields->lastFps && minF == m_fields->lastMin &&
            maxF == m_fields->lastMax && showFps == m_fields->lastShowFps) return;
        m_fields->lastFps = fps;
        m_fields->lastMin = minF;
        m_fields->lastMax = maxF;
        m_fields->lastShowFps = showFps;

        std::string text;
        if (showFps) text += fmt::format("FPS: {}\n", fps);
        for (int n = minF; n <= maxF; ++n) {
            text += fmt::format("{}f: {} CPS\n", n, fmtCps(static_cast<double>(fps) / n));
        }
        if (!text.empty()) text.pop_back();

        label->setString(text.c_str());
        this->applyStyle();
    }
};
