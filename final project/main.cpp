#include <iostream>
#include <fstream>
#include <chrono>
#include <string>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <opencv2/opencv.hpp>
#include "overlay.h"
#include "detector.h"
#include "verifier.h"
#include "gesture.h"
#include "classifier.h"

using namespace std;
using namespace cv;
using Clock = chrono::steady_clock;

static const char* gestureName(GestureType g) {
    switch (g) {
    case GestureType::FIST: return "FIST";
    case GestureType::PALM: return "PALM";
    case GestureType::PEACE: return "PEACE";
    default: return "NONE";
    }
}

int main() {
    const string cascadePath =
        "C:/Users/ASUS/Desktop/software silseub/opencv/sources/data/haarcascades_cuda/haarcascade_frontalface_default.xml";
    const string featurePath =
        "C:/Users/ASUS/Desktop/software silseub/final project/final project/resources/owner_features.bin";
    const string gestureFeaturePath =
        "C:/Users/ASUS/Desktop/software silseub/final project/final project/resources/gesture_features.yml";

    const double verificationThreshold = 0.85;
    const double gestureThreshold = 0.85;
    const double gestureMargin = 0.02;
    const int requiredFaceSamples = 10;
    const int requiredGestureSamples = 10;
    const int requiredStableFrames = 5;
    const int faceInterval = 4;

    FaceDetector detector;
    FaceVerifier verifier;
    HandGesture gesture;
    GestureClassifier classifier;

    if (!detector.load(cascadePath)) {
        cerr << "Cannot load Haar cascade: " << cascadePath << endl;
        return -1;
    }
    if (verifier.loadFeatures(featurePath)) cout << "Owner features loaded.\n";
    else cout << "No registered owner. Press R to register.\n";
    if (classifier.load(gestureFeaturePath)) cout << "Gesture features loaded.\n";
    else cout << "No saved gestures. Register with F, P, V.\n";

    VideoCapture camera(0);
    if (!camera.isOpened()) { cerr << "Cannot open webcam.\n"; return -1; }
    camera.set(CAP_PROP_FRAME_WIDTH, 640);
    camera.set(CAP_PROP_FRAME_HEIGHT, 480);
    camera.set(CAP_PROP_BUFFERSIZE, 1); 

    DesktopOverlay overlay;
    if (!overlay.create(GetModuleHandleW(nullptr))) {
        cerr << "Cannot create PixelPaw overlay.\n";
        return -1;
    }

    bool registeringFace = false;
    GestureType registeringGesture = GestureType::NONE;
    int gestureSamples = 0;
    GestureType previousGesture = GestureType::NONE;
    GestureType stableGesture = GestureType::NONE;
    int stableFrames = 0;
    auto lastFaceSampleTime = Clock::now() - chrono::seconds(1);
    auto lastGestureSampleTime = Clock::now() - chrono::seconds(1);
    auto lastFaceTime = Clock::now();
    bool faceSeen = false;
    PawAction lastAction = PawAction::IDLE;
    vector<Rect> faces;
    bool ownerVerified = false;
    double faceSimilarity = 0.0;
    int frameNumber = 0;
    Mat frame;

    cout << "Controls: R=face, F=fist, P=palm, V=peace, ESC=exit.\n";
    cout << "Click the webcam window before pressing a registration key.\n";

    while (overlay.isRunning()) {
        camera >> frame;
        if (frame.empty()) break;
        ++frameNumber;
        flip(frame, frame, 1);

        const Rect bounds(0, 0, frame.cols, frame.rows);
        const int roiSize = min(200, min(frame.cols, frame.rows));
        Rect handROI(frame.cols - roiSize - 20, (frame.rows - roiSize) / 2,
            roiSize, roiSize);
        handROI &= bounds;
        Mat handImage;
        if (handROI.area() > 0) handImage = frame(handROI);

        vector<float> handHOG;
        if (!handImage.empty()) handHOG = gesture.extractHOG(handImage);
        double fistScore = 0, palmScore = 0, peaceScore = 0;
        GestureType predicted = GestureType::NONE;

        if (registeringGesture != GestureType::NONE) {
            double elapsed = chrono::duration<double>(
                Clock::now() - lastGestureSampleTime).count();
            if (elapsed >= 0.35 && handHOG.size() == 225) {
                classifier.addSample(registeringGesture, handHOG);
                ++gestureSamples;
                lastGestureSampleTime = Clock::now();
                cout << gestureName(registeringGesture) << " sample "
                    << gestureSamples << "/" << requiredGestureSamples << endl;
                if (gestureSamples >= requiredGestureSamples) {
                    if (classifier.save(gestureFeaturePath))
                        cout << "Gesture registration saved.\n";
                    else cerr << "ERROR saving gesture features. Check resources folder.\n";
                    registeringGesture = GestureType::NONE;
                }
            }
            previousGesture = stableGesture = GestureType::NONE;
            stableFrames = 0;
        }
        else if (handHOG.size() == 225) {
            fistScore = classifier.getGestureSimilarity(GestureType::FIST, handHOG);
            palmScore = classifier.getGestureSimilarity(GestureType::PALM, handHOG);
            peaceScore = classifier.getGestureSimilarity(GestureType::PEACE, handHOG);
            struct Score { GestureType type; double value; };
            Score scores[] = { {GestureType::FIST, fistScore},
                              {GestureType::PALM, palmScore},
                              {GestureType::PEACE, peaceScore} };
            sort(begin(scores), end(scores), [](const Score& a, const Score& b) {
                return a.value > b.value;
                });
            if (scores[0].value >= gestureThreshold &&
                scores[0].value - scores[1].value >= gestureMargin)
                predicted = scores[0].type;

            if (predicted != GestureType::NONE && predicted == previousGesture)
                ++stableFrames;
            else stableFrames = (predicted == GestureType::NONE ? 0 : 1);
            previousGesture = predicted;
            stableGesture = (stableFrames >= requiredStableFrames)
                ? predicted : GestureType::NONE;
        }

        const bool runFace = (frameNumber % faceInterval == 1) || registeringFace;
        if (runFace) {
            faces = detector.detect(frame);
            ownerVerified = false;
            faceSimilarity = 0.0;
            if (!faces.empty()) {
                faceSeen = true;
                lastFaceTime = Clock::now();
                auto largest = max_element(faces.begin(), faces.end(),
                    [](const Rect& a, const Rect& b) { return a.area() < b.area(); });
                Rect safe = (*largest) & bounds;
                if (safe.area() > 0) {
                    Mat faceROI = frame(safe);
                    if (registeringFace) {
                        double elapsed = chrono::duration<double>(
                            Clock::now() - lastFaceSampleTime).count();
                        if (elapsed >= 0.5 && verifier.registerFace(faceROI)) {
                            lastFaceSampleTime = Clock::now();
                            cout << "Face sample " << verifier.getSampleCount()
                                << "/" << requiredFaceSamples << endl;
                        }
                        if (verifier.getSampleCount() >= requiredFaceSamples) {
                            registeringFace = false;
                            if (verifier.saveFeatures(featurePath))
                                cout << "Face registration saved.\n";
                            else cerr << "ERROR saving owner features.\n";
                        }
                    }
                    else if (verifier.isRegistered()) {
                        faceSimilarity = verifier.verifyFace(faceROI);
                        ownerVerified = faceSimilarity >= verificationThreshold;
                    }
                }
            }
        }

        double missingTime = chrono::duration<double>(
            Clock::now() - lastFaceTime).count();
        PawAction action = PawAction::IDLE;
        if (registeringFace || registeringGesture != GestureType::NONE)
            action = PawAction::IDLE;
        else if (stableGesture == GestureType::FIST) action = PawAction::SPIN;
        else if (stableGesture == GestureType::PALM) action = PawAction::SWAY;
        else if (stableGesture == GestureType::PEACE) action = PawAction::SMILE;
        else if (ownerVerified) action = PawAction::EXCITED;
        else if (!faces.empty() || !faceSeen) action = PawAction::IDLE;
        else if (missingTime < 1.0) action = lastAction;
        else if (missingTime < 3.0) action = PawAction::IDLE;
        else action = PawAction::SLEEP;
        overlay.setAction(action);
        lastAction = action;

        if (handROI.area() > 0) {
            rectangle(frame, handROI, Scalar(255, 0, 255), 2);
            putText(frame, "PLACE HAND HERE", Point(handROI.x, max(20, handROI.y - 10)),
                FONT_HERSHEY_SIMPLEX, 0.5, Scalar(255, 0, 255), 1);
        }
        for (const auto& face : faces)
            rectangle(frame, face, Scalar(0, 255, 0), 2);

        string status = "NO FACE";
        if (registeringFace) status = "REGISTERING FACE " +
            to_string(verifier.getSampleCount()) + "/" + to_string(requiredFaceSamples);
        else if (!verifier.isRegistered()) status = "PRESS R TO REGISTER FACE";
        else if (ownerVerified) status = "OWNER VERIFIED";
        else if (!faces.empty()) status = "UNKNOWN FACE";
        putText(frame, status, Point(15, 30), FONT_HERSHEY_SIMPLEX,
            0.55, Scalar(0, 255, 0), 2);
        ostringstream ss;
        ss << fixed << setprecision(2) << "F:" << fistScore
            << " P:" << palmScore << " V:" << peaceScore;
        putText(frame, ss.str(), Point(15, 65), FONT_HERSHEY_SIMPLEX,
            0.5, Scalar(255, 255, 255), 1);
        string gestureStatus = registeringGesture == GestureType::NONE
            ? string("Gesture: ") + gestureName(stableGesture)
            : string("REGISTERING ") + gestureName(registeringGesture) + " " +
            to_string(gestureSamples) + "/" + to_string(requiredGestureSamples);
        putText(frame, gestureStatus, Point(15, 100), FONT_HERSHEY_SIMPLEX,
            0.6, Scalar(0, 255, 255), 2);
        putText(frame, "R:Face F:Fist P:Palm V:Peace ESC:Quit",
            Point(15, frame.rows - 15), FONT_HERSHEY_SIMPLEX,
            0.45, Scalar(255, 255, 255), 1);

        imshow("PixelPaw - Camera", frame);
        overlay.updateFrame();
        int key = waitKey(1);
        if (key == 27) break;
        if (key == 'r' || key == 'R') {
            registeringFace = true;
            registeringGesture = GestureType::NONE;
            verifier.clearRegistration();
            lastFaceSampleTime = Clock::now() - chrono::seconds(1);
            cout << "Registering owner face...\n";
        }
        GestureType requested = GestureType::NONE;
        if (key == 'f' || key == 'F') requested = GestureType::FIST;
        if (key == 'p' || key == 'P') requested = GestureType::PALM;
        if (key == 'v' || key == 'V') requested = GestureType::PEACE;
        if (requested != GestureType::NONE) {
            registeringFace = false;
            registeringGesture = requested;
            classifier.clearSamples(requested); 
            gestureSamples = 0;
            previousGesture = stableGesture = GestureType::NONE;
            stableFrames = 0;
            lastGestureSampleTime = Clock::now() - chrono::seconds(1);
            cout << "Registering " << gestureName(requested) << "...\n";
        }
    }
    camera.release();
    destroyAllWindows();
    return 0;
}
