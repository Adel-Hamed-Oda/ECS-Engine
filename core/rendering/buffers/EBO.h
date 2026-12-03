#pragma once

#include <cstddef>
#include <vector>

class EBO {
public:
    unsigned int ID = 0;

    EBO() = default;

    EBO(size_t count, const void* data, unsigned int usage = 0x88E4);
    explicit EBO(const std::vector<unsigned int>& indices, unsigned int usage = 0x88E4);

    EBO(const EBO&) = delete;
    EBO& operator=(const EBO&) = delete;

    EBO(EBO&& other) noexcept
        : ID(other.ID), count(other.count)
    {
        other.ID = 0;
        other.count = 0;
    }

    EBO& operator=(EBO&& other) noexcept {
        if (this != &other) {
            Delete();
            ID = other.ID;
            count = other.count;
            other.ID = 0;
            other.count = 0;
        }
        return *this;
    }

    ~EBO() {
        Delete();
    }

    bool IsValid() const { return ID != 0; }
    size_t GetCount() const { return count; }
    void Bind() const;
    static void Unbind();
    void Delete();

private:
    size_t count = 0;
};
