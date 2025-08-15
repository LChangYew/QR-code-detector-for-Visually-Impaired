#include <opencv2/opencv.hpp>
#include "QRDetection.h"
#include "QRReader.h"
#include "RoutePlanner.h"
#include "VI_UI.h"
#include <thread>
#include <chrono>
#include <atomic>

using namespace std;
using namespace cv;

int main() {
    // Camera setup
    VideoCapture cap(0);
    if (!cap.isOpened()) {
        cout << "Error: Could not open camera." << endl;
        return -1;
    }

    QRDetector detector("all");
    QRReader qrReader;
    VI_UI ui;
    RoutePlanner planner;

    // Load the map
    if (!planner.loadMap("FloorMap.csv")) {
        cout << "Error: Failed to load map!" << endl;
        return -1;
    }

    Mat frame;
    string currentPos, destination;
    Point center;

    atomic<bool> isSpeaking(false);

    auto speakIfNotSpeaking = [&](const string& message) {
        if (!isSpeaking) {
            isSpeaking = true;
            std::thread([&ui, &isSpeaking, message]() {
                ui.prompt(message);
                isSpeaking = false;
                }).detach();
        }
        };

    // Initial prompt
    speakIfNotSpeaking("Please scan the QR code.");

    // Warm-up frames for camera exposure
    for (int i = 0; i < 30; ++i) {
        cap >> frame;
        if (frame.empty()) continue;
        imshow("Camera", frame);
        waitKey(30);
    }

    // Step 1: QR Code Detection to get current position
    // Step 1: QR Code Detection with centering guidance
    auto lastPromptTime = chrono::steady_clock::now();
    string lastInstruction = "";

    while (true) {
        cap >> frame;
        if (frame.empty()) break;

        // Step 1a: Centering guidance
        if (detector.detectQR(frame, center)) {
            Point screenCenter(frame.cols / 2, frame.rows / 2);
            Point vec = center - screenCenter;

            string direction;
            if (abs(vec.x) < 50 && abs(vec.y) < 50) {
                direction = "Hold still. QR is centered.";
            }
            else if (vec.x > 50) {
                direction = "Move camera to the right.";
            }
            else if (vec.x < -50) {
                direction = "Move camera to the left.";
            }

            if (norm(vec) > 100) {
                direction += " Move closer to the QR code.";
            }

            auto now = chrono::steady_clock::now();
            bool instructionChanged = (direction != lastInstruction);
            bool enoughTimePassed = chrono::duration_cast<chrono::seconds>(now - lastPromptTime).count() > 2;

            if (instructionChanged || enoughTimePassed) {
                speakIfNotSpeaking(direction);
                lastPromptTime = now;
                lastInstruction = direction;
            }

            // Step 1b: Try to decode QR when centered
            if (abs(vec.x) < 50 && abs(vec.y) < 50 && norm(vec) < 100) {
                string detectedID = qrReader.detectAndDecode(frame);
                if (!detectedID.empty()) {
                    cout << "QR Code detected: " << detectedID << endl;
                    ui.speak("QR code detected. You are at " + detectedID);
                    currentPos = detectedID; // Store for pathfinding
                    break;
                }
            }

        }
        else {
            string direction = "No QR code detected. Please rotate slowly.";
            auto now = chrono::steady_clock::now();
            bool instructionChanged = (direction != lastInstruction);
            bool enoughTimePassed = chrono::duration_cast<chrono::seconds>(now - lastPromptTime).count() > 2;

            if (instructionChanged || enoughTimePassed) {
                speakIfNotSpeaking(direction);
                lastPromptTime = now;
                lastInstruction = direction;
            }
        }

        imshow("Camera", frame);
        if (waitKey(30) == 27) break;
    }


    // Step 2: If no QR code found, exit
    if (currentPos.empty()) {
        ui.speak("No QR code detected. Exiting program.");
        return 0;
    }

    // Step 3: Ask for destination via voice
    speakIfNotSpeaking("Please say your destination ID.");
    destination = ui.listen();
    speakIfNotSpeaking("You said " + destination);

    // Step 4: Plan route
    vector<string> path = planner.findPath(currentPos, destination);
    if (path.empty()) {
        ui.speak("No valid path found from " + currentPos + " to " + destination);
        return 0;
    }

    // Step 5: Give initial turn instruction
    if (path.size() > 1) {
        string turnInstr = planner.getTurnInstruction(path[0], path[1]);
        speakIfNotSpeaking(turnInstr);
        this_thread::sleep_for(chrono::seconds(2));
    }

    // Step 6: Guide step-by-step
    for (size_t i = 1; i < path.size(); ++i) {
        speakIfNotSpeaking("Proceed to " + path[i]);
        this_thread::sleep_for(chrono::seconds(2));
    }

    // Step 7: Arrival message
    speakIfNotSpeaking("Destination reached.");
    this_thread::sleep_for(chrono::seconds(3));

    return 0;
}
