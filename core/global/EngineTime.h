#pragma once

#include <vector>

class Engine;

class Time
{
    friend class Engine;

private:
    inline static int _frames = 0;
    inline static float _time = 0.0f;
    inline static float _deltaTime = 0.0f;
    inline static float _FPS = 0.0f;
    inline static float _immediateFPS = 0.0f;

public:
    // Read-only access for users to query time information
    inline static const int& frames = _frames;
    inline static const float& time = _time;
    inline static const float& deltaTime = _deltaTime;
    inline static const float& FPS = _FPS;
    inline static const float& immediateFPS = _immediateFPS;

    inline static float timeScale = 1.0f;

private:
    // Only Engine is allowed to call Update
    static void Update(float* lastFrameTime, float currentTime)
    {
        const float currentFrameTime = currentTime;
        const float unscaledDelta = (currentFrameTime > *lastFrameTime)
            ? (currentFrameTime - *lastFrameTime)
            : 0.0f;
        _frames++;
        _deltaTime = unscaledDelta * timeScale;
        *lastFrameTime = currentFrameTime;
        _time += _deltaTime;
        if (_deltaTime > 0.0f)
            _immediateFPS = 1.0f / _deltaTime;
        else
            _immediateFPS = 0.0f;

        static std::vector<float> deltaBuffer;
        static float deltaSum = 0.0f;
        if (deltaBuffer.size() > 600)
        {
            deltaSum -= deltaBuffer.front();
            deltaBuffer.erase(deltaBuffer.begin());
        }
        deltaBuffer.push_back(unscaledDelta);
        deltaSum += unscaledDelta;

        if (_frames % 60 == 0 && deltaSum > 0.0f)
            _FPS = (static_cast<float>(deltaBuffer.size()) / deltaSum);
    }
};
