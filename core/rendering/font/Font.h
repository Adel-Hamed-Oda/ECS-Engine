#pragma once

#include <string>
#include <map>
#include <memory>
#include <utility>
#include <glm/glm.hpp>

class Renderer;

class Font {
    friend class Renderer;

public:
    struct Character {
        unsigned int TextureID = 0; // ID handle of the glyph texture
        glm::ivec2   Size{ 0 };     // Size of glyph
        glm::ivec2   Bearing{ 0 };  // Offset from baseline to left/top of glyph
        long         Advance = 0;   // Offset to advance to next glyph
    };

    explicit Font(const std::string& fontPath = "fonts/arial.ttf", float pixelSize = 48.0f)
        : fontPath(fontPath), pixelSize(pixelSize)
    {
        Load();
    }

    static std::shared_ptr<Font> Create(const std::string& fontPath = "fonts/arial.ttf", float pixelSize = 48.0f)
    {
        return std::make_shared<Font>(fontPath, pixelSize);
    }

    Font(const Font&) = delete;
    Font& operator=(const Font&) = delete;

    Font(Font&& other) noexcept
        : fontPath(std::move(other.fontPath)),
          pixelSize(other.pixelSize),
          loaded(other.loaded),
          characters(std::move(other.characters))
    {
        other.loaded = false;
        other.characters.clear();
    }

    Font& operator=(Font&& other) noexcept
    {
        if (this != &other)
        {
            Cleanup();

            fontPath = std::move(other.fontPath);
            pixelSize = other.pixelSize;
            loaded = other.loaded;
            characters = std::move(other.characters);

            other.loaded = false;
            other.characters.clear();
        }
        return *this;
    }

    ~Font() { Cleanup(); }

    bool IsValid() const { return loaded && !characters.empty(); }
    const std::string& GetFontPath() const { return fontPath; }
    float GetPixelSize() const { return pixelSize; }

    const Character* GetCharacter(char c) const
    {
        auto it = characters.find(c);
        return (it != characters.end()) ? &it->second : nullptr;
    }

    const std::map<char, Character>& GetCharacters() const { return characters; }

private:
    inline static void* ft = nullptr;

    std::string fontPath;
    float pixelSize = 48.0f;
    bool loaded = false;
    std::map<char, Character> characters;

    void Cleanup();
    void Load();
};
