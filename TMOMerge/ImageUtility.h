#ifndef IMAGEUTILITY_H
#define IMAGEUTILITY_H

#include <memory>
#include "TMOImage.h"

namespace ImageUtility {
    std::shared_ptr<TMOImage> ResizeTMOImage(
	    TMOImage &image, int width, int height);
}

#endif // IMAGEUTILITY_H