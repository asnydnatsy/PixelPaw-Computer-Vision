#include "renderer.h"

using namespace cv;

void PixelPawRenderer::draw(Mat& canvas, int x, int y,
    PawEmotion emotion, int scale)
{
    Scalar white(255, 255, 255);
    Scalar dark(45, 35, 35);
    Scalar pink(180, 130, 255);
    Scalar outline(210, 210, 210);

    auto pixel = [&](int px, int py, int w, int h, Scalar color)
        {
            rectangle(canvas,
                Rect(x + px * scale, y + py * scale,
                    w * scale, h * scale),
                color, FILLED);
        };

    // Cloud Body
    pixel(10, 4, 8, 2, white);
    pixel(8, 6, 12, 2, white);
    pixel(6, 8, 16, 3, white);

    pixel(4, 11, 20, 3, white);
    pixel(3, 14, 22, 4, white);

    pixel(5, 18, 18, 3, white);
    pixel(8, 21, 12, 2, white);

    // Fluffy Top Bumps
    pixel(6, 9, 5, 4, white);
    pixel(11, 5, 7, 6, white);
    pixel(18, 9, 5, 4, white);

    // Cheeks
    pixel(6, 16, 3, 2, pink);
    pixel(19, 16, 3, 2, pink);

    if (emotion == PawEmotion::IDLE)
    {
        // Eyes
        pixel(9, 12, 2, 3, dark);
        pixel(17, 12, 2, 3, dark);

        // Mouth
        pixel(13, 17, 2, 1, dark);
    }
    else if (emotion == PawEmotion::HAPPY)
    {
        // Happy Eyes
        pixel(9, 13, 3, 1, dark);
        pixel(17, 13, 3, 1, dark);

        // Happy Mouth
        pixel(12, 17, 4, 2, dark);
        pixel(13, 19, 2, 1, dark);
    }
    else if (emotion == PawEmotion::SMILE)
    {
        // Smiling Eyes
        pixel(9, 13, 3, 1, dark);
        pixel(17, 13, 3, 1, dark);

        // Smile
        pixel(11, 17, 1, 2, dark);
        pixel(12, 19, 4, 1, dark);
        pixel(16, 17, 1, 2, dark);
    }
    else if (emotion == PawEmotion::SLEEP)
    {
        // Closed Eyes
        pixel(9, 14, 3, 1, dark);
        pixel(17, 14, 3, 1, dark);

        // Small Mouth
        pixel(13, 18, 2, 1, dark);
    }
}