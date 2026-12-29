#pragma once

#include <chrono>
#include "renderer.h"

enum class PawAction
{
    IDLE,
    SWAY,
    SPIN,
    SMILE,
    EXCITED,
    SLEEP
};

class PixelPawController
{
public:
    PixelPawController();

    void setAction(PawAction action);
    void update();

    PawAction getAction() const;
    PawEmotion getEmotion() const;

    int getOffsetY() const;
    double getRotation() const;

    int getOffsetX() const;

private:
    PawAction currentAction;
    PawEmotion currentEmotion;

    int offsetX = 0;
    int offsetY;
    double rotation;

    std::chrono::steady_clock::time_point actionStart;
};