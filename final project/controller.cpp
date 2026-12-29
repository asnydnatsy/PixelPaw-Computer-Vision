#include "controller.h"
#include <cmath>

PixelPawController::PixelPawController()
{
    currentAction = PawAction::IDLE;
    currentEmotion = PawEmotion::IDLE;

    offsetX = 0;
    offsetY = 0;
    rotation = 0.0;

    actionStart = std::chrono::steady_clock::now();
}

void PixelPawController::setAction(PawAction action)
{
    currentAction = action;
    actionStart = std::chrono::steady_clock::now();

    offsetX = 0;
    offsetY = 0;
    rotation = 0.0;
}

void PixelPawController::update()
{
    auto now = std::chrono::steady_clock::now();

    double t = std::chrono::duration<double>(
        now - actionStart
    ).count();

    offsetX = 0;
    offsetY = 0;
    rotation = 0.0;

    switch (currentAction)
    {
    case PawAction::IDLE:
        currentEmotion = PawEmotion::IDLE;
        break;

    case PawAction::SPIN:
        currentEmotion = PawEmotion::HAPPY;

        rotation = std::fmod(t * 360.0, 360.0);
        break;

    case PawAction::SMILE:
        currentEmotion = PawEmotion::SMILE;
        break;

    case PawAction::EXCITED:
        currentEmotion = PawEmotion::HAPPY;

        offsetY = -static_cast<int>(
            20.0 * std::abs(std::sin(t * 8.0))
            );
        break;

    case PawAction::SLEEP:
        currentEmotion = PawEmotion::SLEEP;
        break;

    case PawAction::SWAY:
        currentEmotion = PawEmotion::HAPPY;

        offsetX = static_cast<int>(
            20.0 * std::sin(t * 3.0)
            );
        break;
    }
}

PawAction PixelPawController::getAction() const
{
    return currentAction;
}

PawEmotion PixelPawController::getEmotion() const
{
    return currentEmotion;
}

int PixelPawController::getOffsetX() const
{
    return offsetX;
}

int PixelPawController::getOffsetY() const
{
    return offsetY;
}

double PixelPawController::getRotation() const
{
    return rotation;
}