#ifndef MERGE_METHOD_H
#define MERGE_METHOD_H

#include "SourceImage.h"

#include <memory>
#include <utility>
#include <vector>

class MergeMethod {
public:
    virtual ~MergeMethod() = default;

    void addInputImage(std::shared_ptr<SourceImage> image) {
        inputImages.push_back(std::move(image));
    }

    void setOutputImage(std::shared_ptr<TMOImage> image) {
        outputImage = std::move(image);
    }

    virtual void transform() = 0;

    std::shared_ptr<TMOImage> getOutputImage() const {
        return outputImage;
    }

protected:
    std::vector<std::shared_ptr<SourceImage>> inputImages;
    std::shared_ptr<TMOImage> outputImage;
};

#endif // MERGE_METHOD_H
