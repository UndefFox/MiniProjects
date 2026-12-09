#include "rawimage.h"

#include <cstdlib>
#include <cmath>



RawImage::RawImage(uint32_t width, uint32_t height) :
    data(width * height),
    height(height),
    width(width)
{ }

void RawImage::drawLine(int x, int y, int X, int Y) {
    int dx = std::abs(X - x);
    int dy = -std::abs(Y - y);
    int sx = x < X ? 1 : -1;
    int sy = y < Y ? 1 : -1;
    int err = dx + dy;

    data[cordToIndex(x, y)] -= 1;
    while (true) {
        data[cordToIndex(x, y)] += 1;

        if (x == X && y == Y) break;

        int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y += sy;
        }
    }
}

void RawImage::applyGaussianBlur() {
    uint32_t n = std::max<uint32_t>(std::min(width, height) * 0.005, 1);
    n |= 1;

    std::vector<float> kernel = createGaussianKernel(n);
    int radius = n / 2;

    std::vector<float> temp(width * height, 0.0f);
    std::vector<uint32_t> output(width * height);

    for (uint32_t y = 0; y < height; ++y) {
        for (uint32_t x = 0; x < width; ++x) {
            float acc = 0.0f;
            for (int k = -radius; k <= radius; ++k) {
                int nx = (int)x + k;
                if (nx < 0) nx = 0;
                if (nx >= (int)width) nx = (int)width - 1;

                acc += (float)data[cordToIndex(nx, y)] * kernel[k + radius];
            }
            temp[cordToIndex(x, y)] = acc;
        }
    }

    for (uint32_t x = 0; x < width; ++x) {
        for (uint32_t y = 0; y < height; ++y) {
            float acc = 0.0f;
            for (int k = -radius; k <= radius; ++k) {
                int ny = (int)y + k;
                if (ny < 0) ny = 0;
                if (ny >= (int)height) ny = (int)height - 1;

                acc += temp[cordToIndex(x, ny)] * kernel[k + radius];
            }
            output[cordToIndex(x, y)] = (uint32_t)(acc + 0.5f);
        }
    }

    data.swap(output);
}

namespace {
constexpr double k = 6.0;
constexpr double c = 0.3;
constexpr double floor = 0.1;

double sigmoid(double z) {
    return 1.0 / (1.0 + std::exp(-z));
}

double sigmoidRemap(double x) {
    const double low = sigmoid(-k * c);
    const double high = sigmoid(k * (1.0 - c));

    return std::min(floor + (1.0 - floor) * (sigmoid(k * (x - c)) - low) / (high - low), 1.0);
}

}

std::vector<unsigned char> RawImage::toRGB(uint8_t r, uint8_t g, uint8_t b, Curve curve, uint32_t peak) const {
    std::vector<unsigned char> output;
    output.reserve(data.size() * 3);

    for (uint32_t y = 0; y < height; ++y) {
        for (uint32_t x = 0; x < width; ++x) {
            uint32_t val = data[cordToIndex(x, y)];

            double intensity = static_cast<double>(val) / peak;
            if (intensity != 0) {
                switch (curve) {
                    case Curve::Constant:
                        intensity = 1.0; break;
                    case Curve::Linear:
                        intensity = std::max(intensity, 0.2); break;
                    case Curve::Sigmoid:
                        intensity = sigmoidRemap(intensity); break;
                }
            }

            uint8_t pr = static_cast<uint8_t>(std::min(255.0, intensity * r));
            uint8_t pg = static_cast<uint8_t>(std::min(255.0, intensity * g));
            uint8_t pb = static_cast<uint8_t>(std::min(255.0, intensity * b));

            output.push_back(pr);
            output.push_back(pg);
            output.push_back(pb);
        }
    }

    return output;
}

std::vector<float> RawImage::createGaussianKernel(int n) {
    std::vector<float> kernel(n);
    float sigma = n / 3.0f;
    float sum = 0.0f;
    int radius = n / 2;

    for (int i = 0; i < n; ++i) {
        int x = i - radius;
        kernel[i] = std::exp(-(x * x) / (2 * sigma * sigma));
        sum += kernel[i];
    }

    for (int i = 0; i < n; ++i) {
        kernel[i] /= sum;
    }

    return kernel;
}

