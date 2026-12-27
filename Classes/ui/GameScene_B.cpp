// Contribution split for GitHub attribution.
// Original file: Classes/ui/GameScene.cpp
// B (刘茁希): point, refresh, audio (coordinate conversion, drawing, audio).
// The complete buildable implementation remains in the original Canvas submission.

#include "GameScene.hpp"
#include "audio/include/AudioEngine.h"

namespace puzzle2048 {
using namespace cocos2d;
using Audio = cocos2d::experimental::AudioEngine;

namespace {
Color4B color(int rgb) {
    return Color4B((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255, 255);
}
}  // namespace

Vec2 GameScene::point(Vec2 location) const {
    const Vec2 local = art_->convertToNodeSpace(location);
    return Vec2(local.x, GameView::height - local.y);
}

void GameScene::refresh() {
    art_->clear();
    captions_->removeAllChildren();
    for (const auto& block : view_.blocks()) {
        const auto& r = block.area;
        const int y = GameView::height - r.y;
        art_->drawSolidRect(Vec2(r.x,y-r.height), Vec2(r.x+r.width,y), Color4F(color(block.rgb)));
    }
    for (const auto& entry : view_.labels()) {
        auto* label = Label::createWithSystemFont(entry.value, "Microsoft YaHei", entry.size);
        label->setTextColor(color(entry.rgb));
        label->setPosition(entry.x, GameView::height-entry.y);
        captions_->addChild(label);
    }
    audio();
}

void GameScene::audio() {
    const std::string next = view_.music();
    const Cue cue = view_.takeCue();
    if (track_ != next || cue != Cue::None || !view_.soundEnabled()) {
        if (effectId_ >= 0) {
            Audio::stop(effectId_);
            effectId_ = -1;
        }
    }
    if (track_ != next) {
        if (musicId_ >= 0) {
            Audio::stop(musicId_);
        }
        track_ = next;
        musicId_ = track_.empty() ? -1 : Audio::play2d("audio/"+track_+".mp3", true, 0.45f);
    }
    if (cue != Cue::None) {
        const char* effect = cue == Cue::Clear ? "clear" : (cue == Cue::Over ? "over" : "redeem");
        effectId_ = Audio::play2d(std::string("audio/")+effect+".mp3", false, 0.95f);
    }
}

}  // namespace puzzle2048
