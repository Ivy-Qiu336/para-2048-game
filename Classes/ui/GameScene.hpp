#pragma once

#include "cocos2d.h"
#include "GameView.hpp"

namespace puzzle2048 {

class GameScene final : public cocos2d::Scene {
public:
    CREATE_FUNC(GameScene);
    bool init() override;

private:
    GameScene();
    void onKey(cocos2d::EventKeyboard::KeyCode key);
    void refresh();
    void audio();
    cocos2d::Vec2 point(cocos2d::Vec2 location) const;

    GameView view_;
    cocos2d::DrawNode* art_ = nullptr;
    cocos2d::Node* captions_ = nullptr;
    std::string track_;
    int musicId_ = -1;
    int effectId_ = -1;
};

} 
