// cpp | detector.h | C++17 | target: TFLite C API inference
#pragma once
#include <vector>
#include <string>
#include <cstdint>
#include "aim_core.h"

struct TfLiteModel;
struct TfLiteInterpreter;
struct TfLiteInterpreterOptions;

class Detector {
public:
    Detector(const std::string& model_path, int input_size = 300);
    ~Detector();

    Detector(const Detector&) = delete;
    Detector& operator=(const Detector&) = delete;

    // input: RGBA8888 pixel buffer, width, height
    // output: list target dalam koordinat image asli
    std::vector<Target> detect(const uint8_t* rgba, int width, int height);

    bool ok() const { return interpreter_ != nullptr; }

private:
    TfLiteModel* model_ = nullptr;
    TfLiteInterpreter* interpreter_ = nullptr;
    TfLiteInterpreterOptions* options_ = nullptr;
    int input_size_;
    std::vector<uint8_t> input_buf_;
};
