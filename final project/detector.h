#pragma once

#include <opencv2/opencv.hpp>
#include <vector>
#include <string>

class FaceDetector
{
public:
    bool load(const std::string& cascadePath);

    std::vector<cv::Rect> detect(const cv::Mat& frame);

private:
    cv::CascadeClassifier faceCascade;
};