#include "detector.h"

using namespace cv;
using namespace std;

bool FaceDetector::load(const string& cascadePath)
{
    return faceCascade.load(cascadePath);
}

vector<Rect> FaceDetector::detect(const Mat& frame)
{
    vector<Rect> faces;

    if (frame.empty() || faceCascade.empty())
        return faces;

    Mat gray;

    if (frame.channels() == 3)
        cvtColor(frame, gray, COLOR_BGR2GRAY);
    else if (frame.channels() == 4)
        cvtColor(frame, gray, COLOR_BGRA2GRAY);
    else
        gray = frame.clone();

    equalizeHist(gray, gray);

    faceCascade.detectMultiScale(
        gray,
        faces,
        1.1,
        5,
        0,
        Size(60, 60)
    );

    return faces;
}