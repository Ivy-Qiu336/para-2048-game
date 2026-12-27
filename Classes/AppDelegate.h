#ifndef PUZZLE2048_APP_DELEGATE_H
#define PUZZLE2048_APP_DELEGATE_H

#include "cocos2d.h"

class AppDelegate final : private cocos2d::Application {
public:
    void initGLContextAttrs() override;
    bool applicationDidFinishLaunching() override;
    void applicationDidEnterBackground() override;
    void applicationWillEnterForeground() override;
};

#endif
