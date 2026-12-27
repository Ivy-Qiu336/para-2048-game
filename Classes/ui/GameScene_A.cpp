// Contribution split for GitHub attribution.
// Original file: Classes/ui/GameScene.cpp
// A (邱栎): constructor, init, onKey (input registration and forwarding).
// The complete buildable implementation remains in the original Canvas submission.

#include "GameScene.hpp"

namespace puzzle2048 {
using namespace cocos2d;

GameScene::GameScene() : view_(FileUtils::getInstance()->getWritablePath()) {}

bool GameScene::init() {
    if (!Scene::init()) {
        return false;
    }
    art_ = DrawNode::create();
    captions_ = Node::create();
    const auto origin = Director::getInstance()->getVisibleOrigin();
    art_->setPosition(origin);
    captions_->setPosition(origin);
    addChild(art_);
    addChild(captions_);

    auto* keyboard = EventListenerKeyboard::create();
    keyboard->onKeyPressed = [this](EventKeyboard::KeyCode key, Event*) { onKey(key); };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(keyboard, this);
    auto* touch = EventListenerTouchOneByOne::create();
    touch->onTouchBegan = [](Touch*, Event*) { return true; };
    touch->onTouchEnded = [this](Touch* input, Event*) {
        const auto start = point(input->getStartLocation());
        const auto end = point(input->getLocation());
        view_.gesture(static_cast<int>(start.x), static_cast<int>(start.y),
                      static_cast<int>(end.x), static_cast<int>(end.y));
        refresh();
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(touch, this);
    refresh();
    return true;
}

void GameScene::onKey(EventKeyboard::KeyCode key) {
    using Key = EventKeyboard::KeyCode;
    switch (key) {
        case Key::KEY_ESCAPE: view_.act(Action::Menu); break;
        case Key::KEY_KP_ENTER: case Key::KEY_ENTER: view_.confirm(); break;
        case Key::KEY_Z: case Key::KEY_CAPITAL_Z: view_.act(Action::Undo); break;
        case Key::KEY_H: case Key::KEY_CAPITAL_H: view_.act(Action::Hint); break;
        case Key::KEY_A: case Key::KEY_CAPITAL_A: case Key::KEY_LEFT_ARROW:
            view_.move(Direction::Left); break;
        case Key::KEY_D: case Key::KEY_CAPITAL_D: case Key::KEY_RIGHT_ARROW:
            view_.move(Direction::Right); break;
        case Key::KEY_W: case Key::KEY_CAPITAL_W: case Key::KEY_UP_ARROW:
            view_.move(Direction::Up); break;
        case Key::KEY_S: case Key::KEY_CAPITAL_S: case Key::KEY_DOWN_ARROW:
            view_.move(Direction::Down); break;
        default: return;
    }
    refresh();
}

}  // namespace puzzle2048
