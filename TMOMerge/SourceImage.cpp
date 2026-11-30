#include "SourceImage.h"

SourceImage::SourceImage(std::shared_ptr<TMOImage> image, double exposure)
    : image(image), exposure(exposure) {}

 std::shared_ptr<TMOImage> SourceImage::getImage() const {
    return image;
}

double SourceImage::getExposure() const {
    return exposure;
}
