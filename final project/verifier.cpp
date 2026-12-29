#include "verifier.h"

#include <cmath>
#include <fstream>
#include <algorithm>
#include <cstdint>

using namespace cv;
using namespace std;

FaceVerifier::FaceVerifier()
{
    initializeUniformLookup();
}

void FaceVerifier::initializeUniformLookup()
{
    int index = 0;

    for (int pattern = 0; pattern < 256; pattern++)
    {
        int transitions = 0;

        for (int i = 0; i < 8; i++)
        {
            int current = (pattern >> i) & 1;
            int next = (pattern >> ((i + 1) % 8)) & 1;

            if (current != next)
                transitions++;
        }

        if (transitions <= 2)
        {
            uniformLookup[pattern] = index;
            index++;
        }
        else
        {
            uniformLookup[pattern] = 58;
        }
    }
}

Mat FaceVerifier::computeLBP(const Mat& face)
{
    if (face.empty())
        return Mat();

    Mat gray;

    if (face.channels() == 3)
        cvtColor(face, gray, COLOR_BGR2GRAY);
    else if (face.channels() == 4)
        cvtColor(face, gray, COLOR_BGRA2GRAY);
    else
        gray = face.clone();

    resize(gray, gray, Size(128, 128));

    Mat lbp = Mat::zeros(gray.size(), CV_8UC1);

    for (int y = 1; y < gray.rows - 1; y++)
    {
        for (int x = 1; x < gray.cols - 1; x++)
        {
            uchar center = gray.at<uchar>(y, x);

            unsigned char code = 0;

            code |= (gray.at<uchar>(y - 1, x - 1) >= center) << 7;
            code |= (gray.at<uchar>(y - 1, x) >= center) << 6;
            code |= (gray.at<uchar>(y - 1, x + 1) >= center) << 5;
            code |= (gray.at<uchar>(y, x + 1) >= center) << 4;
            code |= (gray.at<uchar>(y + 1, x + 1) >= center) << 3;
            code |= (gray.at<uchar>(y + 1, x) >= center) << 2;
            code |= (gray.at<uchar>(y + 1, x - 1) >= center) << 1;
            code |= (gray.at<uchar>(y, x - 1) >= center);

            lbp.at<uchar>(y, x) = code;
        }
    }

    return lbp;
}

vector<float> FaceVerifier::extractFeatures(const Mat& face)
{
    Mat lbp = computeLBP(face);

    vector<float> features;

    if (lbp.empty())
        return features;

    const int blockSize = 32;
    const int stride = 16;
    const int bins = 59;

    for (int y = 0; y <= 128 - blockSize; y += stride)
    {
        for (int x = 0; x <= 128 - blockSize; x += stride)
        {
            float histogram[59] = {};

            for (int yy = y; yy < y + blockSize; yy++)
            {
                for (int xx = x; xx < x + blockSize; xx++)
                {
                    int code = lbp.at<uchar>(yy, xx);

                    int bin = uniformLookup[code];

                    histogram[bin]++;
                }
            }

            float sum = 0.0f;

            for (int i = 0; i < bins; i++)
                sum += histogram[i];

            if (sum > 0)
            {
                for (int i = 0; i < bins; i++)
                    histogram[i] /= sum;
            }

            for (int i = 0; i < bins; i++)
                features.push_back(histogram[i]);
        }
    }

    return features;
}

bool FaceVerifier::registerFace(const Mat& face)
{
    if (face.empty())
        return false;

    vector<float> features = extractFeatures(face);

    if (features.size() != 2891)
        return false;

    registeredFeatures.push_back(features);

    return true;
}

void FaceVerifier::clearRegistration()
{
    registeredFeatures.clear();
}

double FaceVerifier::cosineSimilarity(
    const vector<float>& a,
    const vector<float>& b)
{
    if (a.size() != b.size() || a.empty())
        return 0.0;

    double dot = 0.0;
    double normA = 0.0;
    double normB = 0.0;

    for (size_t i = 0; i < a.size(); i++)
    {
        dot += a[i] * b[i];
        normA += a[i] * a[i];
        normB += b[i] * b[i];
    }

    if (normA == 0.0 || normB == 0.0)
        return 0.0;

    return dot / (sqrt(normA) * sqrt(normB));
}

double FaceVerifier::verifyFace(const Mat& face)
{
    if (face.empty() || registeredFeatures.empty())
        return 0.0;

    vector<float> features = extractFeatures(face);

    if (features.empty())
        return 0.0;

    double maxSimilarity = 0.0;

    for (const auto& registered : registeredFeatures)
    {
        double similarity = cosineSimilarity(
            registered,
            features
        );

        if (similarity > maxSimilarity)
            maxSimilarity = similarity;
    }

    return maxSimilarity;
}

bool FaceVerifier::saveFeatures(const string& filename)
{
    if (registeredFeatures.empty())
        return false;

    ofstream file(filename, ios::binary);

    if (!file.is_open())
        return false;

    const uint32_t magic = 0x50505732;
    const uint32_t count =
        static_cast<uint32_t>(registeredFeatures.size());

    const uint32_t dimension = 2891;

    file.write(
        reinterpret_cast<const char*>(&magic),
        sizeof(magic)
    );

    file.write(
        reinterpret_cast<const char*>(&count),
        sizeof(count)
    );

    file.write(
        reinterpret_cast<const char*>(&dimension),
        sizeof(dimension)
    );

    for (const auto& features : registeredFeatures)
    {
        if (features.size() != dimension)
            return false;

        file.write(
            reinterpret_cast<const char*>(features.data()),
            dimension * sizeof(float)
        );
    }

    return file.good();
}

bool FaceVerifier::loadFeatures(const string& filename)
{
    ifstream file(filename, ios::binary);

    if (!file.is_open())
        return false;

    uint32_t magic = 0;
    uint32_t count = 0;
    uint32_t dimension = 0;

    file.read(
        reinterpret_cast<char*>(&magic),
        sizeof(magic)
    );

    file.read(
        reinterpret_cast<char*>(&count),
        sizeof(count)
    );

    file.read(
        reinterpret_cast<char*>(&dimension),
        sizeof(dimension)
    );

    if (!file ||
        magic != 0x50505732 ||
        count == 0 ||
        count > 100 ||
        dimension != 2891)
    {
        return false;
    }

    vector<vector<float>> loadedFeatures;

    for (uint32_t i = 0; i < count; i++)
    {
        vector<float> features(dimension);

        file.read(
            reinterpret_cast<char*>(features.data()),
            dimension * sizeof(float)
        );

        if (!file)
            return false;

        loadedFeatures.push_back(features);
    }

    registeredFeatures = loadedFeatures;

    return true;
}

bool FaceVerifier::isRegistered() const
{
    return !registeredFeatures.empty();
}

int FaceVerifier::getSampleCount() const
{
    return static_cast<int>(registeredFeatures.size());
}