#include "QRDetection.h"
#include <opencv2/imgproc.hpp>
#include <opencv2/highgui.hpp>
#include <cmath>
#include <cfloat>

QRDetector::QRDetector(string color) {
    targetColor = color;
    setColorBounds(color);
}

void QRDetector::setColorBounds(string color) {
    if (color == "red")
    {
        lowerBound = Scalar(0, 100, 100);
        upperBound = Scalar(10, 255, 255);
    }
    else if (color == "green")
    {
        lowerBound = Scalar(35, 50, 50);
        upperBound = Scalar(85, 255, 255);
    }
    else if (color == "blue")
    {
        lowerBound = Scalar(90, 50, 50);
        upperBound = Scalar(130, 255, 255);
    }
    else {
        lowerBound = Scalar(90, 50, 50);
        upperBound = Scalar(130, 255, 255);
    }
}

bool QRDetector::detectQR(Mat& frame, Point& qrCenter) {
    Mat hsv, maskRed, maskGreen, maskBlue, mask;
    cvtColor(frame, hsv, COLOR_BGR2HSV);

    // Red mask (using two HSV ranges)
    Mat red1, red2;
    inRange(hsv, Scalar(0, 80, 50), Scalar(10, 255, 255), red1);
    inRange(hsv, Scalar(160, 80, 50), Scalar(180, 255, 255), red2);
    maskRed = red1 | red2;

    // Green mask
    inRange(hsv, Scalar(35, 50, 50), Scalar(85, 255, 255), maskGreen);

    // Blue mask
    inRange(hsv, Scalar(90, 50, 50), Scalar(130, 255, 255), maskBlue);

    // Combine all color masks
    mask = maskRed | maskGreen | maskBlue;

    // Optional: noise reduction
    erode(mask, mask, Mat(), Point(-1, -1), 1);
    dilate(mask, mask, Mat(), Point(-1, -1), 1);

    vector<vector<Point>> contours;
    findContours(mask, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

    if (contours.empty()) return false;

    Point bestCenter;
    float minDistance = FLT_MAX;
    Point screenCenter(frame.cols / 2, frame.rows / 2);

    for (const auto& contour : contours) {
        double area = contourArea(contour);
        if (area < 300) continue;

        Rect bound = boundingRect(contour);
        Point center = (bound.br() + bound.tl()) * 0.5;

        float distance = norm(center - screenCenter);
        if (distance < minDistance) {
            minDistance = distance;
            bestCenter = center;
        }

        rectangle(frame, bound, Scalar(0, 255, 0), 2);
        circle(frame, center, 4, Scalar(255, 0, 0), -1);
    }

    if (minDistance < FLT_MAX) {
        qrCenter = bestCenter;
        arrowedLine(frame, screenCenter, bestCenter, Scalar(0, 0, 255), 2);
        return true;
    }

    return false;
}
