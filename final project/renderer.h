#pragma once

#include <opencv2/opencv.hpp>

enum class PawEmotion
{
    IDLE,
    HAPPY,
    SMILE,
    SLEEP
};

class PixelPawRenderer
{
public:
    void draw(cv::Mat& canvas, int x, int y,
        PawEmotion emotion, int scale = 4);
};