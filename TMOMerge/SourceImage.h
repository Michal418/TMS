#ifndef SOURCE_IMAGE_H
#define SOURCE_IMAGE_H

#include "TMO.h"

class SourceImage {
public:
    SourceImage(std::shared_ptr<TMOImage> image, double exposure);

    std::shared_ptr<TMOImage> getImage() const;
    double getExposure() const;

private:
    std::shared_ptr<TMOImage> image;
    double exposure;

};

#endif
