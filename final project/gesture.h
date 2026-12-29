#pragma once
#include <opencv2/opencv.hpp>
#include <vector>

class HandGesture {
public:
    cv::Mat preprocessHOG(const cv::Mat& handROI);
    std::vector<float> extractHOG(const cv::Mat& handROI);
};
