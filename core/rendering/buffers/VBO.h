#pragma once

#include <cstddef>
#include <vector>

class VBO {
public:
    unsigned int ID = 0;

    VBO() = default;

    VBO(std::ptrdiff_t sizeInBytes, const void* data, unsigned int usage = 0x88E4);

    template <typename T>
    explicit VBO(const std::vector<T>& data, unsigned int usage = 0x88E4)
        : VBO(static_cast<std::ptrdiff_t>(data.size() * sizeof(T)), data.data(), usage) {}

    VBO(const VBO&) = delete;
    VBO& operator=(const VBO&) = delete;

    VBO(VBO&& other) noexcept : ID(other.ID) {
        other.ID = 0;
    }

    VBO& operator=(VBO&& other) noexcept {
        if (this != &other) {
            Delete();
            ID = other.ID;
            other.ID = 0;
        }
        return *this;
    }

    ~VBO() {
        Delete();
    }

    bool IsValid() const { return ID != 0; }
    void Bind() const;
    static void Unbind();
    void Delete();
};
