#pragma once

#include "common/common.export.h"

#include <any>
#include <string>

namespace uranus {

    using Attribute = std::any;


    class COMMON_API AttributeMap {

    public:
        AttributeMap();
        virtual ~AttributeMap();

    protected:
        virtual Attribute GetOrCreate(const std::string &name) = 0;
    };
}
