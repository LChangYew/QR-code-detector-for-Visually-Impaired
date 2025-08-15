#ifndef QR_READER_H
#define QR_READER_H

#include <opencv2/opencv.hpp>
#include <string>

using namespace std;
using namespace cv;

class QRReader {
public:
    string decodeQR(Mat& frame);
    string detectAndDecode(const Mat& frame);
};

#endif
