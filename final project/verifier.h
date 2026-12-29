#pragma once

#include <opencv2/opencv.hpp>
#include <vector>
#include <string>

class FaceVerifier
{
public:
    FaceVerifier();

    cv::Mat computeLBP(const cv::Mat& face);

    std::vector<float> extractFeatures(const cv::Mat& face);

    bool registerFace(const cv::Mat& face);

    void clearRegistration();

    double verifyFace(const cv::Mat& face);

    bool saveFeatures(const std::string& filename);

    bool loadFeatures(const std::string& filename);

    bool isRegistered() const;

    int getSampleCount() const;

private:
    std::vector<std::vector<float>> registeredFeatures;

    int uniformLookup[256];

    void initializeUniformLookup();

    double cosineSimilarity(
        const std::vector<float>& a,
        const std::vector<float>& b
    );
};