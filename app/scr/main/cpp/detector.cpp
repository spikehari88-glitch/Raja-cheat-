// cpp | detector.cpp | C++17 | target: TFLite C API inference
#include "detector.h"
#include <cstring>
#include <algorithm>
#include <android/log.h>
#include "tensorflow/lite/c/c_api.h"

#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "FFDetector", __VA_ARGS__)

Detector::Detector(const std::string& model_path, int input_size)
    : input_size_(input_size) {
    model_ = TfLiteModelCreateFromFile(model_path.c_str());
    if (!model_) {
        LOGE("failed to load model: %s", model_path.c_str());
        return;
    }

    options_ = TfLiteInterpreterOptionsCreate();
    TfLiteInterpreterOptionsSetNumThreads(options_, 2);

    interpreter_ = TfLiteInterpreterCreate(model_, options_);
    if (!interpreter_) {
        LOGE("failed to create interpreter");
        TfLiteInterpreterOptionsDelete(options_);
        options_ = nullptr;
        TfLiteModelDelete(model_);
        model_ = nullptr;
        return;
    }

    TfLiteInterpreterAllocateTensors(interpreter_);
    input_buf_.resize(input_size_ * input_size_ * 3);
}

Detector::~Detector() {
    if (interpreter_) TfLiteInterpreterDelete(interpreter_);
    if (options_) TfLiteInterpreterOptionsDelete(options_);
    if (model_) TfLiteModelDelete(model_);
}

std::vector<Target> Detector::detect(const uint8_t* rgba, int width, int height) {
    std::vector<Target> out;
    if (!interpreter_) return out;

    // resize RGBA → RGB input_size x input_size (bilinear sederhana)
    const int in_w = input_size_;
    const int in_h = input_size_;
    for (int y = 0; y < in_h; ++y) {
        int src_y = y * height / in_h;
        for (int x = 0; x < in_w; ++x) {
            int src_x = x * width / in_w;
            const uint8_t* p = rgba + (src_y * width + src_x) * 4;
            uint8_t* q = input_buf_.data() + (y * in_w + x) * 3;
            q[0] = p[0];
            q[1] = p[1];
            q[2] = p[2];
        }
    }

    TfLiteTensor* input = TfLiteInterpreterGetInputTensor(interpreter_, 0);
    if (!input) return out;

    // model SSD biasanya input float [1, H, W, 3] atau uint8
    if (input->type == kTfLiteFloat32) {
        std::vector<float> fbuf(input_buf_.size());
        for (size_t i = 0; i < input_buf_.size(); ++i) {
            fbuf[i] = input_buf_[i] / 255.0f;
        }
        TfLiteTensorCopyFromBuffer(input, fbuf.data(), fbuf.size() * sizeof(float));
    } else if (input->type == kTfLiteUInt8) {
        TfLiteTensorCopyFromBuffer(input, input_buf_.data(), input_buf_.size());
    } else {
        LOGE("unsupported input type: %d", input->type);
        return out;
    }

    if (TfLiteInterpreterInvoke(interpreter_) != kTfLiteOk) {
        LOGE("invoke failed");
        return out;
    }

    // output SSD: boxes [1][N][4], classes [1][N], scores [1][N], count [1]
    int num = TfLiteInterpreterGetOutputTensorCount(interpreter_);
    if (num < 4) return out;

    const TfLiteTensor* t_boxes  = TfLiteInterpreterGetOutputTensor(interpreter_, 0);
    const TfLiteTensor* t_scores = TfLiteInterpreterGetOutputTensor(interpreter_, 2);
    const TfLiteTensor* t_count  = TfLiteInterpreterGetOutputTensor(interpreter_, 3);

    if (!t_boxes || !t_scores || !t_count) return out;

    int max_det = t_scores->dims->data[1];
    int count = static_cast<int>(
        t_count->data.f ? t_count->data.f[0] : t_count->data.i32[0]
    );
    count = std::min(count, max_det);

    const float* boxes = t_boxes->data.f;
    const float* scores = t_scores->data.f;

    for (int i = 0; i < count; ++i) {
        float score = scores[i];
        if (score < 0.45f) continue;
        // box = [top, left, bottom, right] ternormalisasi
        const float* b = boxes + i * 4;
        float cy = (b[0] + b[2]) * 0.5f * height;
        float cx = (b[1] + b[3]) * 0.5f * width;
        out.push_back({cx, cy, score});
    }
    return out;
}
