#include "core/rendering/font/Font.h"

#include <glad/gl.h>
#include <ft2build.h>
#include FT_FREETYPE_H

#include <iostream>
#include <vector>

void Font::Cleanup()
{
    for (const auto& [character, ch] : characters)
    {
        if (ch.TextureID != 0 && glad_glDeleteTextures)
            glDeleteTextures(1, &ch.TextureID);
    }
    characters.clear();
    loaded = false;
}

void Font::Load()
{
    if (fontPath.empty())
    {
        std::cerr << "ERROR::FREETYPE: Font path is empty." << std::endl;
        return;
    }

    FT_Library ftLib = static_cast<FT_Library>(ft);
    if (!ftLib)
    {
        if (FT_Init_FreeType(&ftLib) != 0)
        {
            std::cerr << "ERROR::FREETYPE: Could not init FreeType Library" << std::endl;
            return;
        }
        ft = ftLib;
    }

    FT_Face face = nullptr;
    std::vector<std::string> candidates = {
        fontPath,
        "fonts/" + fontPath,
        "../" + fontPath,
        "../fonts/" + fontPath,
        "C:/Windows/Fonts/consola.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/calibri.ttf",
        "C:/Windows/Fonts/segoeui.ttf"
    };

    bool loadedFace = false;
    for (const auto& path : candidates) {
        if (path.empty()) continue;
        if (FT_New_Face(ftLib, path.c_str(), 0, &face) == 0) {
            loadedFace = true;
            break;
        }
    }

    if (!loadedFace)
    {
        std::cerr << "ERROR::FREETYPE: Failed to load font: " << fontPath << std::endl;
        return;
    }

    const FT_UInt resolvedSize = (pixelSize > 0.0f) ? static_cast<FT_UInt>(pixelSize) : 48u;
    FT_Set_Pixel_Sizes(face, 0, resolvedSize);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // disable byte-alignment restriction

    for (unsigned char c = 0; c < 128; c++)
    {
        // load character glyph
        if (FT_Load_Char(face, c, FT_LOAD_RENDER))
        {
            std::cout << "ERROR::FREETYPE: Failed to load Glyph: " << c << std::endl;
            continue;
        }
        // generate texture
        unsigned int texture = 0;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_RED,
            face->glyph->bitmap.width,
            face->glyph->bitmap.rows,
            0,
            GL_RED,
            GL_UNSIGNED_BYTE,
            face->glyph->bitmap.buffer
        );
        // set texture options
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        // now store character for later use
        Character character = {
            texture,
            glm::ivec2(face->glyph->bitmap.width, face->glyph->bitmap.rows),
            glm::ivec2(face->glyph->bitmap_left, face->glyph->bitmap_top),
            face->glyph->advance.x
        };
        characters.emplace(static_cast<char>(c), character);
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    FT_Done_Face(face);
    loaded = true;
}
