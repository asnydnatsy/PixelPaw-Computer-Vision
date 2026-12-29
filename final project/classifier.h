#pragma once
#include <opencv2/opencv.hpp>
#include <vector>
#include <string>

enum class GestureType { NONE, FIST, PALM, PEACE };

class GestureClassifier {
public:
    void addSample(GestureType gesture, const std::vector<float>& features);
    void clearSamples(GestureType gesture);
    int getSampleCount(GestureType gesture) const;
    bool save(const std::string& path) const;
    bool load(const std::string& path);
    GestureType predict(const std::vector<float>& features, double& similarity) const;
    double getGestureSimilarity(GestureType gesture, const std::vector<float>& features) const;
private:
    std::vector<std::vector<float>> fistSamples, palmSamples, peaceSamples;
    std::vector<std::vector<float>>* samplesFor(GestureType gesture);
    const std::vector<std::vector<float>>* samplesFor(GestureType gesture) const;
    double cosineSimilarity(const std::vector<float>& a, const std::vector<float>& b) const;
};
