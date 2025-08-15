#ifndef QR_DETECTION_H
#define QR_DETECTION_H

#include <opencv2/opencv.hpp>
#include <string>

using namespace cv;
using namespace std;

class QRDetector {
public:
    QRDetector(string color); // color = "red", "blue", or "green"
    bool detectQR(Mat& frame, Point& qrCenter);

private:
    string targetColor;
    Scalar lowerBound, upperBound;
    void setColorBounds(string color);
};

#endif
