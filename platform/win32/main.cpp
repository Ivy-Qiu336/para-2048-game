#include "AppDelegate.h"

#include <windows.h>

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    SetProcessDPIAware();
    AppDelegate app;
    return cocos2d::Application::getInstance()->run();
}
