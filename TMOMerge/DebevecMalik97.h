#ifndef DEBEVECMALIK97_H
#define DEBEVECMALIK97_H

#include <array>
#include <vector>

#include "MergeMethod.h"

using ResponseCurve = std::array<double, 256>;

class DebevecMalik97 : public MergeMethod {
public:
    void transform() override;

private:
    double reconstructRadiance(const ResponseCurve& response,
                            const std::vector<int>& observations,
                            const std::vector<double>& logExposures);
    int quantize(double value);
    ResponseCurve estimateResponse(
        const std::vector<std::vector<int>>& observations,
        const std::vector<double>& logExposures);
    int responseVariable(int code);

    constexpr static int kCodeCount = 256;
    constexpr static int kResponseAnchor = 128;
    constexpr static int kResponseVariableCount = kCodeCount - 1;
    constexpr static double kSmoothness = 100.0;
    constexpr static int kSampleCount = 50;
};

#endif // DEBEVECMALIK97_H
