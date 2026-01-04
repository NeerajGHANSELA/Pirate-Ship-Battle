#pragma once

#include "../Window.h"

class InputManager : public CallbackInterface
{
public:
    InputManager(Window &window);

    void keyCallback(int key, int scancode, int action, int mods) override;

    // void mouseButtonCallback(int button, int action, int mods) override;
    // void cursorPosCallback(double xpos, double ypos) override;
    // void scrollCallback(double xoffset, double yoffset) override;
    // void windowSizeCallback(int width, int height) override;

private:
    Window &window;
};