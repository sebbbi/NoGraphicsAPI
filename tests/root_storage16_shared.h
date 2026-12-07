#pragma once
#include <NoGraphicsAPIUtility/shader_types.h>

struct RootStorage16
{
    float* output;
    float16_t a;
    float16_t b;
    uint32 padding;
};
