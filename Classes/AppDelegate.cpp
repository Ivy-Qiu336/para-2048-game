#include "AppDelegate.h"
#include "audio/include/AudioEngine.h"
#include "ui/GameScene.hpp"
#include <algorithm>
#include "ui/GameView.hpp"

void AppDelegate::initGLContextAttrs() {
    GLContextAttrs attributes = {8, 8, 8, 8, 24, 8, 0};
    cocos2d::GLView::setGLContextAttrs(attributes);
}

bool AppDelegate::applicationDidFinishLaunching() {
    auto* director = cocos2d::Director::getInstance();
    auto* view = director->getOpenGLView();
    const auto designSize = cocos2d::Size(puzzle2048::GameView::width, puzzle2048::GameView::height);

    if (view == nullptr) {
#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32) || (CC_TARGET_PLATFORM == CC_PLATFORM_MAC) || (CC_TARGET_PLATFORM == CC_PLATFORM_LINUX)
        float scale = 1.0f;
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
        RECT area{};
        if (SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0)) {
            scale = std::min(1.0f, std::min((area.right-area.left-32)/designSize.width,
                                            (area.bottom-area.top-56)/designSize.height));
        }
#endif
        view = cocos2d::GLViewImpl::createWithRect(
            "2048 - Number Puzzle", cocos2d::Rect(0, 0, designSize.width*scale, designSize.height*scale), 1.0f, true);
#else
        view = cocos2d::GLViewImpl::create("2048 - Number Puzzle");
#endif
        if (view == nullptr) {
            return false;
        }
        director->setOpenGLView(view);
    }

    view->setDesignResolutionSize(
        designSize.width, designSize.height, ResolutionPolicy::SHOW_ALL);
    director->setDisplayStats(false);
    director->setAnimationInterval(1.0 / 60.0);

    auto* scene = puzzle2048::GameScene::create();
    if (scene == nullptr) {
        return false;
    }
    director->runWithScene(scene);
    return true;
}

void AppDelegate::applicationDidEnterBackground() {
    cocos2d::experimental::AudioEngine::pauseAll();
    cocos2d::Director::getInstance()->stopAnimation();
}

void AppDelegate::applicationWillEnterForeground() {
    cocos2d::Director::getInstance()->startAnimation();
    cocos2d::experimental::AudioEngine::resumeAll();
}
