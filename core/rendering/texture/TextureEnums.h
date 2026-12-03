#pragma once

enum class TextureWrapMode : unsigned int
{
    REPEAT = 0x2901,
    MIRRORED_REPEAT = 0x8370,
    CLAMP_TO_EDGE = 0x812F,
    CLAMP_TO_BORDER = 0x812D
};

enum class TextureFilterMode : unsigned int
{
    NEAREST = 0x2600,
    LINEAR = 0x2601,
    NEAREST_MIPMAP_NEAREST = 0x2700,
    LINEAR_MIPMAP_NEAREST = 0x2701,
    NEAREST_MIPMAP_LINEAR = 0x2702,
    LINEAR_MIPMAP_LINEAR = 0x2703
};

enum class TextureLoadMode
{
    NORMAL,
    MONOTONE
};
