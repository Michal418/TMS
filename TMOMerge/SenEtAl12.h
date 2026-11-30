#ifndef SENETAL12_H
#define SENETAL12_H

#include "MergeMethod.h"

class SenEtAl12 : public MergeMethod {
public:
    void transform() override;

private:
    /** Number of scales (distributed logarithmically) */
    constexpr static int numScales = 10;

    /** Number of iterations at the coarsest scale */
    constexpr static int maxIter = 50;

    /** Minimum number of iterations at the finest scale */
    constexpr static int minIter = 5;

    void generalHdrReconstruction(const std::vector<std::shared_ptr<SourceImage>>& inputLDRs,
        const std::vector<std::vector<std::shared_ptr<TMOImage>>>& inputLDRsPyramid,
        double resizeFac,
        double iterStep);
};

#endif // SENETAL12_H