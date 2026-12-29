# 🐾 PixelPaw — Interactive Virtual Pet

![Language](https://img.shields.io/badge/Language-C++-blue)
![OpenCV](https://img.shields.io/badge/OpenCV-3.4.5-green)
![Platform](https://img.shields.io/badge/Platform-Windows-lightgrey)
![Status](https://img.shields.io/badge/Status-Prototype-orange)

## 📌 Project Overview

PixelPaw is an interactive virtual pet powered by
real-time computer vision. The system uses a webcam
to verify its owner's identity and recognize hand
gestures, allowing users to interact with a virtual
pet through natural movements.

This project was developed as part of an undergraduate
Image Processing and Computer Vision course at
Konkuk University, South Korea, in 2026.

## ✨ Key Features

- Real-time face detection
- Owner registration and face verification
- Hand gesture recognition
- Interactive virtual pet animations
- Gesture-based action control
- Modular C++ software architecture

## 🛠️ Technologies Used

| Technology | Application |
|---|---|
| C++ | Core application development |
| OpenCV 3.4.5 | Real-time image processing |
| LBP | Facial texture feature extraction |
| HOG | Hand gesture feature extraction |
| Cosine Similarity | Face feature comparison |
| CLAHE | Image contrast enhancement |
| Visual Studio | Development environment |

## 🧠 Technical Implementation

### Face Verification

The face verification module uses Local Binary
Patterns (LBP) to extract facial texture features.

- Face ROI: 128 × 128 pixels
- Block size: 32 × 32 pixels
- Block overlap: 50%
- Number of blocks: 49
- Uniform LBP: 59 histogram bins
- Feature vector dimension: 2,891
- Similarity measurement: Cosine similarity

### Hand Gesture Recognition

Hand gestures are recognized using Histogram of
Oriented Gradients (HOG).

- Gesture ROI: 36 × 36 pixels
- Contrast enhancement using CLAHE
- Sobel gradient calculation
- 9 orientation bins
- HOG feature dimension: 225
- Top-3 similarity averaging

Supported gestures:

- FIST
- PALM
- PEACE

### Virtual Pet Interaction

The virtual pet responds to recognized gestures
through different animation states:

- IDLE
- HOP
- ROLL
- HAPPY

## ⚙️ System Architecture

    Webcam Input
         |
         v
    Image Preprocessing
         |
         v
    Feature Extraction
      /           \
    LBP           HOG
     |             |
    Face          Gesture
    Verification  Recognition
      \           /
       v         v
      Interaction Controller
              |
              v
       Virtual Pet Renderer

## 📂 Source Code Structure

| Module | Responsibility |
|---|---|
| main.cpp | Main application pipeline |
| detector.cpp | Detection operations |
| verifier.cpp | Face verification |
| gesture.cpp | Gesture processing |
| classifier.cpp | Gesture classification |
| controller.cpp | Interaction logic |
| overlay.cpp | Visual overlays |
| renderer.cpp | Virtual pet rendering |

## 🚀 Getting Started

### Requirements

- Windows
- Visual Studio
- OpenCV 3.4.5
- Webcam

### Setup

1. Download or clone this repository.
2. Open `final project.sln` in Visual Studio.
3. Configure the OpenCV include and library paths.
4. Build the project in x64 configuration.
5. Run the application.
6. Register your own facial features before use.

Note: Installation on a new computer has not yet
been independently verified. Additional local
configuration may be required.

## 🔒 Privacy

Personal facial registration data is intentionally
excluded from this public repository.

## 🎥 Project Demonstration

Demonstration video and screenshots coming soon.

## 📚 Learning Outcomes

Through this project, I gained practical experience in:

- Real-time computer vision
- Image preprocessing
- Feature extraction and classification
- Human-computer interaction
- Modular software development
- Debugging and system integration

## 🔮 Future Improvements

- Improve gesture recognition accuracy
- Improve robustness under different lighting conditions
- Expand the gesture library
- Introduce additional virtual pet animations
- Explore deep learning-based recognition methods

## 👩‍💻 Developer

**Natasya**

Electrical and Electronic Engineering Student
Konkuk University, South Korea

- GitHub: https://github.com/asnydnatsy
- Portfolio: https://asnydnatsy.github.io/portfolio/
