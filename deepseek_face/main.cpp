#include <opencv2/core.hpp>
#include <opencv2/videoio.hpp>
#include <opencv2/highgui.hpp>
#include "opencv2/imgproc.hpp"
#include <opencv2/objdetect.hpp>
#include <opencv2/imgcodecs.hpp>
#include "face.h"
#include "ocr.h"
#include <iostream>
#include <fstream>
#include <stdio.h>
#include <ctime>

using namespace cv;
using namespace std;
using namespace aip;

int main(int, char**)
{
    Mat frame;
    Mat grayImag;
    Mat equalizeImag;

    CascadeClassifier Classifier("/usr/share/opencv4/haarcascades/haarcascade_frontalface_alt2.xml");

    vector<Rect> allface;

    Mat faceImag;
    vector<uchar> jpgbuf;

    std::string base64Imag;
    Json::Value result;
    Json::Value ocr_result;

    time_t sec;

    tm * local_time;

    char buffer[64] = {0};
    //--- INITIALIZE VIDEOCAPTURE
    VideoCapture cap;
    // open the default camera using default API
    // cap.open(0);
    // OR advance usage: select any API backend
    int deviceID = 0;             // 0 = open default camera
    int apiID = cv::CAP_ANY;      // 0 = autodetect default API
    // open selected camera using selected API
    cap.open(deviceID, apiID);
    // check if we succeeded
    if (!cap.isOpened()) {
        cerr << "ERROR! Unable to open camera\n";
        return -1;
    }
    //--- GRAB AND WRITE LOOP
    //cout << "Start grabbing" << endl
    //    << "Press any key to terminate" << endl;

    // 设置APPID/AK/SK
    std::string app_id = "YOUR_APP_ID_HERE";
    std::string api_key = "YOUR_API_KEY_HERE";
    std::string secret_key = "YOUR_SECRET_KEY_HERE";

    aip::Face client(app_id, api_key, secret_key);
    aip::Ocr client_ocr(app_id, api_key, secret_key);

    // 打开CSV记录文件
    std::ofstream csv_file("record.csv", std::ios::app);
    if (!csv_file.is_open()) {
        cerr << "WARNING: Cannot open record.csv for writing\n";
    }

    for (;;)
    {
        // wait for a new frame from camera and store it into 'frame'
        cap.read(frame);//readding the frame.

        cvtColor(frame,grayImag,COLOR_BGR2GRAY);//turn the colorful frame into gray.

        equalizeHist(grayImag,equalizeImag);

        Classifier.detectMultiScale(equalizeImag,allface);
        if(allface.size()){
            rectangle(equalizeImag,allface[0],Scalar(255,255,0));
            faceImag = equalizeImag(allface[0]);
            imencode(".jpg",faceImag,jpgbuf);

            base64Imag = base64_encode((char*)jpgbuf.data(),jpgbuf.size());

            result = client.face_search_v3(base64Imag,"BASE64","P1", aip::json_null);

            // 百度OCR文字识别
            std::string ocr_text = "";
            std::map<std::string, std::string> ocr_options;
            ocr_result = client_ocr.general_basic(base64Imag, ocr_options);

            if(!ocr_result["error_code"].isNull()){
                ocr_text = "OCR error: " + ocr_result["error_msg"].asString();
            } else if(!ocr_result["words_result"].isNull()){
                // 解析OCR返回的文字结果
                Json::Value words = ocr_result["words_result"];
                for (unsigned int i = 0; i < words.size(); i++) {
                    if (i > 0) ocr_text += " | ";
                    ocr_text += words[i]["words"].asString();
                }
            }

            if(!result["result"].isNull()){
                if(result["result"]["user_list"][0]["score"].asInt() > 80){
                    std::string user_id = result["result"]["user_list"][0]["user_id"].asString();
                    int score = result["result"]["user_list"][0]["score"].asInt();

                    cout << user_id << "," << std::string(buffer) << endl;
                    sec = time(NULL);
                    local_time = localtime(&sec);
                    strftime(buffer,sizeof(buffer),"%Y-%m-%d %H:%M:%S",local_time);

                    putText(equalizeImag, user_id, Point(0,30), FONT_HERSHEY_SIMPLEX, 1, Scalar(255,255,0));
                    putText(equalizeImag, std::string(buffer), Point(0,60), FONT_HERSHEY_SIMPLEX, 1, Scalar(255,255,0));

                    // 显示OCR识别文字
                    if (!ocr_text.empty() && ocr_text.find("OCR error") == std::string::npos) {
                        putText(equalizeImag, "OCR:" + ocr_text.substr(0, 50), Point(0,90), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0,255,0));
                    }

                    // 写入CSV文件: 时间, 用户ID, 置信度, OCR文字
                    if (csv_file.is_open()) {
                        csv_file << "\"" << buffer << "\",\""
                                 << user_id << "\","
                                 << score << ",\""
                                 << ocr_text << "\"" << endl;
                    }
                }
            }
            //cout << result << endl;
        }

        if (frame.empty()) {// check if we succeeded
            cerr << "ERROR! blank frame grabbed\n";
            break;
        }

        imshow("Live", equalizeImag);// show live and wait for a key with timeout long enough to show images
        if (waitKey(5) >= 0)
            break;
    }

    if (csv_file.is_open()) {
        csv_file.close();
    }

    return 0;// the camera will be deinitialized automatically in VideoCapture destructor
}
