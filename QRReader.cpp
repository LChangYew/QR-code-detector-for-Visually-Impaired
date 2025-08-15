#include "QRReader.h"

string QRReader::decodeQR(Mat& frame) {
    QRCodeDetector qrDecoder;
    string data;
    vector<Point> points;

    data = qrDecoder.detectAndDecode(frame, points);
    if (!data.empty()) {
        polylines(frame, points, true, Scalar(255, 0, 0), 2);
    }
    return data;
}

string QRReader::detectAndDecode(const Mat& frame) {
    QRCodeDetector qrDecoder;
    return qrDecoder.detectAndDecode(frame);
}