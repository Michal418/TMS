#include "DebevecMalik97.h"
#include "MergeUtility.h"

#include <algorithm>
#include <array>
#include <climits>
#include <cmath>
#include <stdexcept>

void DebevecMalik97::transform() {
   if (!outputImage) {
      throw std::invalid_argument("An output image must be set before transforming.");
   }
   if (inputImages.size() < 2) {
      throw std::invalid_argument("At least two input images are required.");
   }

   if (!inputImages.front()) {
      throw std::invalid_argument("An input image is null.");
   }
   const auto firstImage = inputImages.front()->getImage();
   if (!firstImage) {
      throw std::invalid_argument("An input image is null.");
   }
   const int width = firstImage->GetWidth();
   const int height = firstImage->GetHeight();
   if (width <= 0 || height <= 0) {
      throw std::invalid_argument("Input image dimensions must be positive.");
   }
   if (width > INT_MAX / height) {
      throw std::invalid_argument("Input image dimensions exceed the supported range.");
   }

   std::vector<double> logExposures;
   logExposures.reserve(inputImages.size());
   std::vector<std::shared_ptr<TMOImage>> sourceImages;
   sourceImages.reserve(inputImages.size());
   for (const auto& input : inputImages) {
      if (!input || !input->getImage()) {
         throw std::invalid_argument("An input image is null.");
      }
      const auto& image = input->getImage();
      if (image.get() == outputImage.get()) {
         throw std::invalid_argument("The output image must not also be an input image.");
      }
      if (image->GetWidth() != width || image->GetHeight() != height) {
         throw std::invalid_argument("All input images must have matching dimensions.");
      }
      const double exposure = input->getExposure();
      if (!std::isfinite(exposure) || exposure <= 0.0) {
         throw std::invalid_argument("Exposure times must be finite and positive.");
      }
      logExposures.push_back(std::log(exposure));
      sourceImages.push_back(image);

      const std::size_t pixelCount =
          static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
      for (std::size_t pixel = 0; pixel < pixelCount; ++pixel) {
         const double* values = image->GetOffset(static_cast<int>(pixel));
         for (int channel = 0; channel < 3; ++channel) {
            if (!std::isfinite(values[channel])) {
               throw std::invalid_argument("Input image samples must be finite.");
            }
         }
      }
   }
   if (std::all_of(logExposures.begin() + 1, logExposures.end(),
                   [&logExposures](double exposure) {
                      return exposure == logExposures.front();
                   })) {
      throw std::invalid_argument("Input images must use different exposure times.");
   }

   const std::size_t pixelCount =
       static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
   const std::size_t sampleCount = std::min(
       static_cast<std::size_t>(kSampleCount), pixelCount);
   std::array<std::vector<std::vector<int>>, 3> samples;
   for (auto& channelSamples : samples) {
      channelSamples.assign(sampleCount, std::vector<int>(inputImages.size()));
   }

   for (std::size_t sample = 0; sample < sampleCount; ++sample) {
      const std::size_t pixel = sampleCount == 1
                                    ? 0
                                    : sample * (pixelCount - 1) / (sampleCount - 1);
      for (std::size_t imageIndex = 0; imageIndex < sourceImages.size(); ++imageIndex) {
         const double* values = sourceImages[imageIndex]->GetOffset(static_cast<int>(pixel));
         for (int channel = 0; channel < 3; ++channel) {
            samples[channel][sample][imageIndex] =
               quantize(values[channel]);
         }
      }
   }

   std::array<ResponseCurve, 3> responseCurves;
   for (int channel = 0; channel < 3; ++channel) {
      responseCurves[channel] =
         estimateResponse(samples[channel], logExposures);
   }

   outputImage->New(width, height, TMO_RGB);
   std::vector<int> pixelObservations(sourceImages.size());
   for (std::size_t pixel = 0; pixel < pixelCount; ++pixel) {
      double* output = outputImage->GetOffset(static_cast<int>(pixel));
      for (int channel = 0; channel < 3; ++channel) {
         for (std::size_t imageIndex = 0; imageIndex < sourceImages.size(); ++imageIndex) {
            const double value =
                sourceImages[imageIndex]->GetOffset(static_cast<int>(pixel))[channel];
            pixelObservations[imageIndex] =
               quantize(value);
         }
         output[channel] = reconstructRadiance(
             responseCurves[channel], pixelObservations, logExposures);
      }
   }
}

double DebevecMalik97::reconstructRadiance(const ResponseCurve& response,
                           const std::vector<int>& observations,
                           const std::vector<double>& logExposures) {
   if (observations.size() != logExposures.size()) {
      throw std::invalid_argument(
          "Each pixel must have one observation per exposure.");
   }

   double weightedLogRadiance = 0.0;
   double totalWeight = 0.0;
   int fallbackCode = 0;
   std::size_t fallbackImage = 0;
   for (std::size_t image = 0; image < observations.size(); ++image) {
      const int code = observations[image];
      if (code < 0 || code >= kCodeCount) {
         throw std::invalid_argument("Pixel codes must be between 0 and 255.");
      }
      const double weight = std::min(code, 255 - code);
      weightedLogRadiance +=
          weight * (response[code] - logExposures[image]);
      totalWeight += weight;
      if (code > fallbackCode) {
         fallbackCode = code;
         fallbackImage = image;
      }
   }

   if (totalWeight > 0.0) {
      return std::exp(weightedLogRadiance / totalWeight);
   }
   if (fallbackCode == 0) {
      return 0.0;
   }
   return std::exp(response[fallbackCode] - logExposures[fallbackImage]);
}

int DebevecMalik97::quantize(double value) {
   return static_cast<int>(std::lround(std::clamp(value, 0.0, 1.0) * 255.0));
}

ResponseCurve DebevecMalik97::estimateResponse(
    const std::vector<std::vector<int>>& observations,
    const std::vector<double>& logExposures) {
   std::vector<std::size_t> usableSamples;
   for (std::size_t sample = 0; sample < observations.size(); ++sample) {
      if (observations[sample].size() != logExposures.size()) {
         throw std::invalid_argument(
             "Each sample must have one observation per exposure.");
      }
      for (int code : observations[sample]) {
         if (code < 0 || code >= kCodeCount) {
            throw std::invalid_argument("Pixel codes must be between 0 and 255.");
         }
      }
      if (std::any_of(observations[sample].begin(), observations[sample].end(),
                      [](int code) { return std::min(code, 255 - code) > 0; })) {
         usableSamples.push_back(sample);
      }
   }
   if (usableSamples.empty()) {
      throw std::invalid_argument(
          "Input images do not contain usable mid-range samples for response calibration.");
   }

   const std::size_t variableCount =
       kResponseVariableCount + usableSamples.size();
   std::vector<std::vector<double>> matrix(
       variableCount, std::vector<double>(variableCount, 0.0));
   std::vector<double> rightHandSide(variableCount, 0.0);

   for (std::size_t sampleIndex = 0; sampleIndex < usableSamples.size(); ++sampleIndex) {
      const auto& sample = observations[usableSamples[sampleIndex]];
      const int irradianceVariable =
          kResponseVariableCount + static_cast<int>(sampleIndex);
      for (std::size_t image = 0; image < sample.size(); ++image) {
         const int code = sample[image];
         const double weight = std::min(code, 255 - code);
         if (weight == 0.0) {
            continue;
         }
         MergeUtility::addEquation(matrix, rightHandSide,
                     {{responseVariable(code), 1.0},
                      {irradianceVariable, -1.0}},
                     logExposures[image], weight);
      }
   }

   for (int code = 1; code < 255; ++code) {
      const double weight = kSmoothness * std::min(code, 255 - code);
      std::vector<std::pair<int, double>> coefficients;
      for (const auto& [responseCode, value] :
           std::array<std::pair<int, double>, 3>{{{code - 1, 1.0},
                                                   {code, -2.0},
                                                   {code + 1, 1.0}}}) {
         if (responseCode != kResponseAnchor) {
            coefficients.emplace_back(responseVariable(responseCode), value);
         }
      }
      MergeUtility::addEquation(matrix, rightHandSide, coefficients, 0.0, weight);
   }

   const std::vector<double> solution =
       MergeUtility::solveLinearSystem(std::move(matrix), std::move(rightHandSide));
   ResponseCurve response{};
   for (int code = 0; code < kCodeCount; ++code) {
      if (code != kResponseAnchor) {
         response[code] = solution[responseVariable(code)];
      }
   }
   response[0] = response[1];
   response[255] = response[254];
   return response;
}

int DebevecMalik97::responseVariable(int code) {
   return code < kResponseAnchor ? code : code - 1;
}