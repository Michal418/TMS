#include "MergeUtility.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace MergeUtility {
   void addEquation(std::vector<std::vector<double>>& matrix,
                  std::vector<double>& rightHandSide,
                  const std::vector<std::pair<int, double>>& coefficients,
                  double target,
                  double weight) {
      for (const auto& [row, rowValue] : coefficients) {
         rightHandSide[row] += weight * rowValue * target;
         for (const auto& [column, columnValue] : coefficients) {
            matrix[row][column] += weight * rowValue * columnValue;
         }
      }
   }

   std::vector<double> solveLinearSystem(std::vector<std::vector<double>> matrix,
                                       std::vector<double> rightHandSide) {
      const std::size_t size = matrix.size();
      double scale = 0.0;
      for (const auto& row : matrix) {
         for (double value : row) {
            scale = std::max(scale, std::abs(value));
         }
      }

      const double regularization = std::max(1.0, scale) * 1e-12;
      for (std::size_t i = 0; i < size; ++i) {
         matrix[i][i] += regularization;
      }

      const double pivotThreshold =
         std::numeric_limits<double>::epsilon() * std::max(1.0, scale) * size;
      for (std::size_t column = 0; column < size; ++column) {
         std::size_t pivot = column;
         for (std::size_t row = column + 1; row < size; ++row) {
            if (std::abs(matrix[row][column]) > std::abs(matrix[pivot][column])) {
               pivot = row;
            }
         }
         if (std::abs(matrix[pivot][column]) <= pivotThreshold) {
            throw std::runtime_error("Could not solve the camera response curve.");
         }
         std::swap(matrix[column], matrix[pivot]);
         std::swap(rightHandSide[column], rightHandSide[pivot]);

         const double diagonal = matrix[column][column];
         for (std::size_t row = column + 1; row < size; ++row) {
            const double factor = matrix[row][column] / diagonal;
            if (factor == 0.0) {
               continue;
            }
            matrix[row][column] = 0.0;
            for (std::size_t j = column + 1; j < size; ++j) {
               matrix[row][j] -= factor * matrix[column][j];
            }
            rightHandSide[row] -= factor * rightHandSide[column];
         }
      }

      std::vector<double> solution(size);
      for (std::size_t row = size; row-- > 0;) {
         double value = rightHandSide[row];
         for (std::size_t column = row + 1; column < size; ++column) {
            value -= matrix[row][column] * solution[column];
         }
         solution[row] = value / matrix[row][row];
      }
      return solution;
   }
}
