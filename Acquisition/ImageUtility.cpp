#include "ImageUtility.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace ImageUtility {
   std::shared_ptr<TMOImage> ResizeTMOImage(
      TMOImage &image, int width, int height)
   {
      const int sourceWidth = image.GetWidth();
      const int sourceHeight = image.GetHeight();
      if (sourceWidth <= 0 || sourceHeight <= 0 || !image.GetData())
         throw std::invalid_argument("Source image must contain pixel data.");
      if (width <= 0 || height <= 0)
         throw std::invalid_argument("Target image dimensions must be positive.");
      const int maxDimensionForThreeChannels =
         std::numeric_limits<int>::max() / 3;
      if (sourceWidth > maxDimensionForThreeChannels / sourceHeight ||
         width > maxDimensionForThreeChannels / height)
         throw std::invalid_argument("Image dimensions exceed the supported range.");

      TMOImage sourceRGB;
      if (sourceRGB.New(image, TMO_RGB, true) < 0)
         throw std::runtime_error("Could not convert source image to RGB.");

      auto resizedImage = std::make_shared<TMOImage>();
      if (resizedImage->New(width, height, TMO_RGB) != 0)
         throw std::runtime_error("Could not allocate resized image.");

      for (int y = 0; y < height; ++y)
      {
         const double sourceY = std::clamp(
            (y + 0.5) * sourceHeight / height - 0.5,
            0.0, static_cast<double>(sourceHeight - 1));
         const int y0 = static_cast<int>(sourceY);
         const int y1 = std::min(y0 + 1, sourceHeight - 1);
         const double yWeight = sourceY - y0;

         for (int x = 0; x < width; ++x)
         {
            const double sourceX = std::clamp(
               (x + 0.5) * sourceWidth / width - 0.5,
               0.0, static_cast<double>(sourceWidth - 1));
            const int x0 = static_cast<int>(sourceX);
            const int x1 = std::min(x0 + 1, sourceWidth - 1);
            const double xWeight = sourceX - x0;

            const double *topLeft = sourceRGB.GetPixel(x0, y0);
            const double *topRight = sourceRGB.GetPixel(x1, y0);
            const double *bottomLeft = sourceRGB.GetPixel(x0, y1);
            const double *bottomRight = sourceRGB.GetPixel(x1, y1);
            double *destination = resizedImage->GetPixel(x, y);

            for (int channel = 0; channel < 3; ++channel)
            {
               const double top = topLeft[channel] * (1.0 - xWeight) +
                  topRight[channel] * xWeight;
               const double bottom = bottomLeft[channel] * (1.0 - xWeight) +
                  bottomRight[channel] * xWeight;
               destination[channel] = top * (1.0 - yWeight) +
                  bottom * yWeight;
            }
         }
      }

      return resizedImage;
   }
}