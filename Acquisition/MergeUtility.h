#ifndef DEBEVECMALIK97_UTILS_H
#define DEBEVECMALIK97_UTILS_H

#include <array>
#include <vector>

namespace MergeUtility {

void addEquation(std::vector<std::vector<double>>& matrix,
                 std::vector<double>& rightHandSide,
                 const std::vector<std::pair<int, double>>& coefficients,
                 double target,
                 double weight);

std::vector<double> solveLinearSystem(std::vector<std::vector<double>> matrix,
                                      std::vector<double> rightHandSide);                 
}

#endif // DEBEVECMALIK97_UTILS_H
