#pragma once

#include <memory>
#include <string>

class AudioSource {
    friend class Engine;

public:
    std::string filePath;
    float volume = 1.0f;
    bool loop = false;
    bool playOnAwake = false;

    AudioSource();
    explicit AudioSource(
        const std::string& filePath,
        float volume = 1.0f,
        bool loop = false,
        bool playOnAwake = false
    );

    AudioSource(const AudioSource&) = delete;
    AudioSource& operator=(const AudioSource&) = delete;

    AudioSource(AudioSource&& other) noexcept;
    AudioSource& operator=(AudioSource&& other) noexcept;

    ~AudioSource();

    void Play();
    void Stop();

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;

    static bool InitEngine();
    static void ShutdownEngine();
};
