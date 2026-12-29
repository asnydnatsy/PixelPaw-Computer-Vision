#include "gesture.h"
#include <cmath>
using namespace cv;
using namespace std;

Mat HandGesture::preprocessHOG(const Mat& roi) {
    if (roi.empty()) return Mat();
    Mat gray, small, enhanced;
    if (roi.channels() == 3) cvtColor(roi, gray, COLOR_BGR2GRAY);
    else if (roi.channels() == 4) cvtColor(roi, gray, COLOR_BGRA2GRAY);
    else gray = roi;
    resize(gray, small, Size(36, 36));
    static Ptr<CLAHE> clahe = createCLAHE(2.0, Size(4, 4));
    clahe->apply(small, enhanced);
    return enhanced;
}

vector<float> HandGesture::extractHOG(const Mat& roi) {
    Mat image = preprocessHOG(roi);
    if (image.empty()) return {};
    Mat gx, gy, magnitude, angle;
    Sobel(image, gx, CV_32F, 1, 0, 3);
    Sobel(image, gy, CV_32F, 0, 1, 3);
    cartToPolar(gx, gy, magnitude, angle, true);
    vector<float> features;
    features.reserve(225);
    for (int by = 0; by <= 24; by += 6) {
        for (int bx = 0; bx <= 24; bx += 6) {
            float histogram[9] = {};
            for (int y = by; y < by + 12; ++y) {
                for (int x = bx; x < bx + 12; ++x) {
                    float a = fmod(angle.at<float>(y, x), 180.0f);
                    if (a < 0) a += 180.0f;
                    int bin = std::min(8, static_cast<int>(a / 20.0f));
                    histogram[bin] += magnitude.at<float>(y, x);
                }
            }
            float sum = 1e-6f;
            for (float h : histogram) sum += h * h;
            float norm = sqrt(sum);
            for (float h : histogram) features.push_back(h / norm);
        }
    }
    return features;
}
