#include "estimator.h"



void Estimator::recordPoint(Point point) {
    runningFunction.moveStart();
    runningFunction.getEntry(runningFunction.size - 1) = point;

    size_t maxIndex = 0;
    for (size_t i = 1; i < runningFunction.size; i++) {
        if (runningFunction.getEntry(i).y > runningFunction.getEntry(maxIndex).y) {
            maxIndex = i;
        }
    }

    if (maxIndex < peakCertainRange ||
        maxIndex + peakCertainRange >= runningFunction.size) {
        return;
    }

    Point peak = runningFunction.getEntry(maxIndex);
    for (size_t i = maxIndex - peakCertainRange; i <= maxIndex + peakCertainRange; i++) {
        if (i != maxIndex && runningFunction.getEntry(i).y > peak.y) {
            return;
        }
    }

    bool isNewPeak = (peaks.getEntry(peaks.size - 1).t != peak.t);

    if (isNewPeak) {
        peaks.moveStart();
        peaks.getEntry(peaks.size - 1) = peak;
    }
}


std::chrono::seconds Estimator::estimateTime(uint32_t goal) const {
    const double y1 = peaks.getEntry(0).y;
    const double y2 = peaks.getEntry(1).y;
    const double y3 = peaks.getEntry(2).y;

    if (y1 == 0) return {};

    const double denominator = y1 - 2.0 * y2 + y3;
    if (denominator == 0.0) return {};

    const double steadyProduction = (y1 * y3 - y2 * y2) / denominator;

    if (steadyProduction <= 0.0) return {};

    const double seconds = static_cast<double>(goal) / steadyProduction;
    return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::duration<double>(seconds));
}


