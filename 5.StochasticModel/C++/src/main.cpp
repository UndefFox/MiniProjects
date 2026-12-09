#include "stb/stb_image.h"
#include <iostream>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb/stb_image_write.h"
#include <iomanip>
#include <sstream>
#include <string>

#include "compute/instance.h"
#include "rawimage.h"
#include "estimator.h"


constexpr Compute::Params computeParams{
    .simulationCountTotal = 1'000'000,
    .seed = 42,
    .timeStep = 0.1f,
    .duration = 20.0f,
    .initX = static_cast<uint32_t>(1e6),
    .initY = 0,
    .initV = 10,
    // If app crashesh with device lost error, lower this value;
    // Single execution takes too long and kernel kills it.
    .stepsPerExecution = 8'000'000
};

// Prevent too small batches from affecting ETC
constexpr size_t noiseFloor = 20;
constexpr int width = 1080;
constexpr int height = 1080;
constexpr int widthStep = width / ((int)(computeParams.duration / computeParams.timeStep) - 1);
constexpr double logScaleMax = 5e7;

constexpr char RESET_LINE[]  = "\x1b[2K\r";

int mapLogToPixel(int value) {
    if (value == 0) return height - 1;

    double logValue = std::log10(value);
    double logMax = std::log10(logScaleMax);

    double ratio = logValue / logMax;

    return std::max<int>((height - 1) * (1.0 - ratio), 0);
}

std::string formatDuration(std::chrono::seconds duration) {
    if (duration == std::chrono::seconds(0)) return "...";

    auto total_seconds = duration.count();
    int hours = total_seconds / 3600;
    int minutes = (total_seconds % 3600) / 60;
    int seconds = total_seconds % 60;

    std::ostringstream oss;
    oss << std::setfill('0') << std::setw(2) << hours << ":"
        << std::setfill('0') << std::setw(2) << minutes << ":"
        << std::setfill('0') << std::setw(2) << seconds;
    return oss.str();
}

int main() {
    RawImage rawImage_x(width, height);
    RawImage rawImage_y(width, height);
    RawImage rawImage_v(width, height);

    Compute::Instance instance(computeParams);

    std::cout << "Starting the execution.\n";

    Estimator estimator{};

    unsigned int counter = 0;
    unsigned int nonTrivialCount = 0;

    const auto tStart = std::chrono::steady_clock::now();
    auto batchDuration = tStart;

    instance.execute([&] (std::span<std::span<const Compute::Frame>> batch) -> void {
        counter += batch.size();

        const auto tNow = std::chrono::steady_clock::now();
        if (batch.size() > noiseFloor) {
            const double dt = std::chrono::duration<double>(tNow - batchDuration).count();

            estimator.recordPoint({
                .y = static_cast<uint32_t>(batch.size() / dt),
                .t = std::chrono::duration_cast<std::chrono::seconds>(tNow - tStart)
            });
        }
        batchDuration = tNow;

        const auto totalEstimate = estimator.estimateTime(computeParams.simulationCountTotal);



        std::cout << RESET_LINE
                  << "Batch: "
                  << counter
                  << '/'
                  << computeParams.simulationCountTotal
                  << " | "
                  << formatDuration(std::chrono::duration_cast<std::chrono::seconds>(tNow - tStart))
                  << " / ~"
                  << formatDuration(totalEstimate)
                  << std::flush;

        for (const auto recording: batch) {
            for (int i = 0; i < recording.size() - 1; i++) {
                rawImage_x.drawLine(
                    i * widthStep,
                    mapLogToPixel(recording[i].x),
                    (i + 1) * widthStep,
                    mapLogToPixel(recording[i + 1].x)
                );

                rawImage_y.drawLine(
                    i * widthStep,
                    mapLogToPixel(recording[i].y),
                    (i + 1) * widthStep,
                    mapLogToPixel(recording[i + 1].y)
                );

                rawImage_v.drawLine(
                    i * widthStep,
                    mapLogToPixel(recording[i].v),
                    (i + 1) * widthStep,
                    mapLogToPixel(recording[i + 1].v)
                );
            }

            if (recording.back().v > 10000) nonTrivialCount++;
        }
    });

    const auto tEnd = std::chrono::steady_clock::now();
    std::cout << "\nSimulation finsihed in: " << formatDuration(std::chrono::duration_cast<std::chrono::seconds>(tEnd - tStart));

    rawImage_x.applyGaussianBlur();
    rawImage_y.applyGaussianBlur();
    rawImage_v.applyGaussianBlur();

    // Heuristic chosen manually for best default
    nonTrivialCount /= 25;
    while (true) {
        const auto peak = std::max<uint32_t>(nonTrivialCount, 1);

        auto image = rawImage_x.toRGB(255, 0, 0, RawImage::Curve::Sigmoid, peak);
        stbi_write_png("./graphX.png", width, height, STBI_rgb, image.data(), 0);
        image = rawImage_y.toRGB(0, 255, 0, RawImage::Curve::Sigmoid, peak);
        stbi_write_png("./graphY.png", width, height, STBI_rgb, image.data(), 0);
        image = rawImage_v.toRGB(0, 0, 255, RawImage::Curve::Sigmoid, peak);
        stbi_write_png("./graphV.png", width, height, STBI_rgb, image.data(), 0);

        std::string input;
        std::cout << "\nEnter peak value for graph (leave empty to exit)\n (current: " << nonTrivialCount << "): " << std::flush;
        std::getline(std::cin, input);

        if (input.empty()) {
            break;
        }

        try {
            nonTrivialCount = std::stod(input);
        } catch (...) {
            // Ignore incorrect input
        }
    }

    return 0;
}