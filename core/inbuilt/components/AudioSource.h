#pragma once

#include <memory>
#include <string>

class AudioSource {
    friend class Engine;

public:
    std::string filePath;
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
    void Pause();
    void Resume();
    void Stop();

    bool IsPlaying() const;
    bool IsPaused() const;

    float GetVolume() const;
    void SetVolume(float newVolume);

    float GetPitch() const;
    void SetPitch(float newPitch);

    float GetLength() const;
    float GetTimePercentage() const;
    void SetTimePercentage(float percentage);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;

    float volume = 1.0f;
    float pitch = 1.0f;
    bool isPaused = false;

    static bool InitEngine();
    static void ShutdownEngine();

public:
    // The volume of everything that is played (0 = silent, 1 = normal). It multiplies the volume of every AudioSource.
    // It can be called before any sound is loaded: the value is kept and used when the audio engine starts.
    static void SetMasterVolume(float masterVolume);
    static float GetMasterVolume();

private:
    bool EnsureLoaded() const;
};
