#include "SenEtAl12.h"

#include <algorithm>
#include <cmath>
#include "ImageUtility.h"

void SenEtAl12::transform()
{
// %%% Initializing the values --------------------
// [h w ~] = size(inputLDRs{1});
// minSizeDim = min(h, w);

   int width = 0;
   int height = 0;
   if (!inputImages.empty() && inputImages.front()) {
      width = inputImages.front()->getImage()->GetWidth();
      height = inputImages.front()->getImage()->GetHeight();
   }

   int minSizeDim = std::min(width, height);

   // if (numScales ~= 1)
   //  resizeFac = (minSizeDim/minImgSize).^(1/(numScales-1));
   // else
   //    resizeFac = 1;
   // end

   double resizeFac = numScales != 1
      ? std::pow(static_cast<double>(minSizeDim) / 64.0, 1.0 / (numScales - 1))
      : 1.0;

   // iterStep = floor((maxIter - minIter) / (numScales - 1));
   // if (isnan(iterStep) || iterStep == inf)
   //    iterStep = 0;
   // end

   double iterStep = std::floor(static_cast<double>(maxIter - minIter) / (numScales - 1));
   if (std::isnan(iterStep) || std::isinf(iterStep)) {
      iterStep = 0.0;
   }

   // %%% Generating multi-scale Images --------------
   // fprintf('Generating input pyramids ...');
   // inputLDRsPyramid = cell(numScales, 1);
   // for i = 1 : numScales
   //    inputLDRsPyramid{i} = cellfun(@(x)max(0,min(1, imresize(x,1/resizeFac^(i-1),DSMethod))), inputLDRs, 'UniformOutput', false);
   // end

   std::vector<std::vector<std::shared_ptr<TMOImage>>> inputLDRsPyramid(numScales);
   for (int i = 0; i < numScales; ++i) {
      inputLDRsPyramid[i].reserve(inputImages.size());
      for (const auto& input : inputImages) {
         if (!input || !input->getImage()) {
            throw std::invalid_argument("An input image is null.");
         }
         const auto& image = input->getImage();
         double scaleFactor = 1.0 / std::pow(resizeFac, static_cast<double>(i));
         const int resizedWidth = std::max(
            1, static_cast<int>(std::lround(image->GetWidth() * scaleFactor)));
         const int resizedHeight = std::max(
            1, static_cast<int>(std::lround(image->GetHeight() * scaleFactor)));
         inputLDRsPyramid[i].push_back(
            ImageUtility::ResizeTMOImage(*image, resizedWidth, resizedHeight));
      }
   }

   generalHdrReconstruction(inputImages, inputLDRsPyramid, resizeFac, iterStep);
}

void SenEtAl12::generalHdrReconstruction(
    const std::vector<std::shared_ptr<SourceImage>>& inputLDRs,
    const std::vector<std::vector<std::shared_ptr<TMOImage>>>& inputLDRsPyramid,
    double resizeFac,
    double iterStep)
{
   int referenceImageIndex = inputLDRs.size() / 2;
   // TODO: use middle exposure image as reference

}