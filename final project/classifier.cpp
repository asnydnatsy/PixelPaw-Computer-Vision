#include "classifier.h"
#include <cmath>
#include <algorithm>
#include <vector>
#include <string>

using namespace std;
using namespace cv;

vector<vector<float>>* GestureClassifier::samplesFor(GestureType g) {
    if (g == GestureType::FIST) return &fistSamples;
    if (g == GestureType::PALM) return &palmSamples;
    if (g == GestureType::PEACE) return &peaceSamples;
    return nullptr;
}
const vector<vector<float>>* GestureClassifier::samplesFor(GestureType g) const {
    if (g == GestureType::FIST) return &fistSamples;
    if (g == GestureType::PALM) return &palmSamples;
    if (g == GestureType::PEACE) return &peaceSamples;
    return nullptr;
}
void GestureClassifier::addSample(GestureType g, const vector<float>& f) {
    auto* s = samplesFor(g);
    if (s && f.size() == 225) s->push_back(f);
}
void GestureClassifier::clearSamples(GestureType g) {
    auto* s = samplesFor(g);
    if (s) s->clear();
}
int GestureClassifier::getSampleCount(GestureType g) const {
    auto* s = samplesFor(g);
    return s ? static_cast<int>(s->size()) : 0;
}
double GestureClassifier::cosineSimilarity(const vector<float>& a, const vector<float>& b) const {
    if (a.size() != b.size() || a.empty()) return 0;
    double dot = 0, aa = 0, bb = 0;
    for (size_t i = 0; i < a.size(); ++i) {
        dot += a[i] * b[i]; aa += a[i] * a[i]; bb += b[i] * b[i];
    }
    if (aa < 1e-12 || bb < 1e-12) return 0;
    return dot / sqrt(aa * bb);
}
double GestureClassifier::getGestureSimilarity(
    GestureType g,
    const vector<float>& f) const
{
    auto* s = samplesFor(g);

    if (!s || s->empty() || f.size() != 225)
        return 0.0;

    vector<double> scores;

    scores.reserve(s->size());

    for (const auto& sample : *s)
    {
        scores.push_back(
            cosineSimilarity(f, sample)
        );
    }

    std::sort(
        scores.begin(),
        scores.end(),
        std::greater<double>()
    );

    size_t count =
        (scores.size() < 3) ? scores.size() : 3;

    double sum = 0.0;

    for (size_t i = 0; i < count; ++i)
    {
        sum += scores[i];
    }

    return sum / static_cast<double>(count);
}
GestureType GestureClassifier::predict(const vector<float>& f, double& similarity) const {
    similarity = 0;
    GestureType result = GestureType::NONE;
    for (GestureType g : {GestureType::FIST, GestureType::PALM, GestureType::PEACE}) {
        double score = getGestureSimilarity(g, f);
        if (score > similarity) { similarity = score; result = g; }
    }
    return result;
}
bool GestureClassifier::save(const string& path) const
{
    FileStorage fs(path, FileStorage::WRITE);

    if (!fs.isOpened())
        return false;

    auto writeSamples =
        [&](const string& name,
            const vector<vector<float>>& samples)
        {
            Mat data(
                static_cast<int>(samples.size()),
                225,
                CV_32F
            );

            for (int r = 0; r < data.rows; r++)
            {
                for (int c = 0; c < 225; c++)
                {
                    data.at<float>(r, c) = samples[r][c];
                }
            }

            fs << name << data;
        };

    writeSamples("fist", fistSamples);
    writeSamples("palm", palmSamples);
    writeSamples("peace", peaceSamples);

    fs.release();

    return true;
}
bool GestureClassifier::load(const string& path)
{
    FileStorage fs(path, FileStorage::READ);

    if (!fs.isOpened())
        return false;

    auto readSamples =
        [&](const string& name,
            vector<vector<float>>& samples)
        {
            Mat data;

            fs[name] >> data;

            samples.clear();

            if (data.empty() ||
                data.cols != 225 ||
                data.type() != CV_32F)
            {
                return;
            }

            for (int r = 0; r < data.rows; r++)
            {
                vector<float> features(225);

                for (int c = 0; c < 225; c++)
                {
                    features[c] = data.at<float>(r, c);
                }

                samples.push_back(features);
            }
        };

    readSamples("fist", fistSamples);
    readSamples("palm", palmSamples);
    readSamples("peace", peaceSamples);

    fs.release();

    return true;
}