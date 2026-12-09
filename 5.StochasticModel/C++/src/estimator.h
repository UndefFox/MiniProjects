#pragma once

#include <chrono>



class Estimator {
public:
    struct Point {
        uint32_t y;
        std::chrono::seconds t;
    };

private:
    template <typename T, size_t s>
    struct RingBuffer {
        static constexpr size_t size = s;
        std::array<T, size> data;
        size_t currentStart;

        T& getEntry(size_t index) { return data[(index + currentStart) % data.size()]; };
        const T& getEntry(size_t index) const { return data[(index + currentStart) % data.size()]; };
        void moveStart() { currentStart = (currentStart + 1) % data.size(); }
    };


private:
    RingBuffer<Point, 3> peaks;
    // Radius in which the point must have the biggest value
    static constexpr int peakCertainRange = 3;
    RingBuffer<Point, 9> runningFunction;


public:
    void recordPoint(Point point);
    std::chrono::seconds estimateTime(uint32_t goal) const;
};
