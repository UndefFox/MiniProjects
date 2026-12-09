#pragma once

#include <cstdint>
#include <vector>



class RawImage {
public:
    enum class Curve {
        Constant,
        Linear,
        Sigmoid
    };


private:
    std::vector<uint32_t> data;
    uint32_t height;
    uint32_t width;


public:
    RawImage() = delete;
    RawImage(uint32_t width, uint32_t height);

    void drawLine(int x, int y, int X, int Y);
    void applyGaussianBlur();
    std::vector<unsigned char> toRGB(uint8_t r, uint8_t g, uint8_t b, Curve curve, uint32_t peak) const;

private:
    inline size_t cordToIndex(uint32_t x, uint32_t y) const { return width * y + x; }
    static std::vector<float> createGaussianKernel(int n);
};
