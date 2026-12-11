#pragma once

#include <algorithm>
#include <string>
#include <unordered_map>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

inline constexpr int MAX_SKELETON_BONES = 128;

struct BoneInfo {
    int id = -1;
    glm::mat4 offsetMatrix = glm::mat4(1.0f);
};

struct SkeletonNode {
    std::string name;
    glm::mat4 localTransform = glm::mat4(1.0f);
    std::vector<SkeletonNode> children;
};

struct SkeletonData {
    std::unordered_map<std::string, BoneInfo> boneMap;
    SkeletonNode rootNode;
    glm::mat4 globalInverseTransform = glm::mat4(1.0f);
    int boneCount = 0;

    bool IsValid() const { return boneCount > 0; }
};

struct KeyPosition {
    glm::vec3 value = glm::vec3(0.0f);
    float timeStamp = 0.0f;
};

struct KeyRotation {
    glm::quat value = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    float timeStamp = 0.0f;
};

struct KeyScale {
    glm::vec3 value = glm::vec3(1.0f);
    float timeStamp = 0.0f;
};

struct BoneChannel {
    std::string boneName;
    std::vector<KeyPosition> positions;
    std::vector<KeyRotation> rotations;
    std::vector<KeyScale> scales;

    glm::vec3 SamplePosition(float timeTicks) const {
        if (positions.empty()) return glm::vec3(0.0f);
        if (positions.size() == 1 || timeTicks <= positions.front().timeStamp) return positions.front().value;
        if (timeTicks >= positions.back().timeStamp) return positions.back().value;

        for (size_t i = 0; i + 1 < positions.size(); ++i) {
            if (timeTicks < positions[i + 1].timeStamp) {
                const float span = positions[i + 1].timeStamp - positions[i].timeStamp;
                const float t = (span > 1e-6f) ? ((timeTicks - positions[i].timeStamp) / span) : 0.0f;
                return glm::mix(positions[i].value, positions[i + 1].value, std::clamp(t, 0.0f, 1.0f));
            }
        }
        return positions.back().value;
    }

    glm::quat SampleRotation(float timeTicks) const {
        if (rotations.empty()) return glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
        if (rotations.size() == 1 || timeTicks <= rotations.front().timeStamp) return glm::normalize(rotations.front().value);
        if (timeTicks >= rotations.back().timeStamp) return glm::normalize(rotations.back().value);

        for (size_t i = 0; i + 1 < rotations.size(); ++i) {
            if (timeTicks < rotations[i + 1].timeStamp) {
                const float span = rotations[i + 1].timeStamp - rotations[i].timeStamp;
                const float t = (span > 1e-6f) ? ((timeTicks - rotations[i].timeStamp) / span) : 0.0f;
                return glm::normalize(glm::slerp(rotations[i].value, rotations[i + 1].value, std::clamp(t, 0.0f, 1.0f)));
            }
        }
        return glm::normalize(rotations.back().value);
    }

    glm::vec3 SampleScale(float timeTicks) const {
        if (scales.empty()) return glm::vec3(1.0f);
        if (scales.size() == 1 || timeTicks <= scales.front().timeStamp) return scales.front().value;
        if (timeTicks >= scales.back().timeStamp) return scales.back().value;

        for (size_t i = 0; i + 1 < scales.size(); ++i) {
            if (timeTicks < scales[i + 1].timeStamp) {
                const float span = scales[i + 1].timeStamp - scales[i].timeStamp;
                const float t = (span > 1e-6f) ? ((timeTicks - scales[i].timeStamp) / span) : 0.0f;
                return glm::mix(scales[i].value, scales[i + 1].value, std::clamp(t, 0.0f, 1.0f));
            }
        }
        return scales.back().value;
    }

    glm::mat4 Evaluate(float timeTicks) const {
        const glm::mat4 T = glm::translate(glm::mat4(1.0f), SamplePosition(timeTicks));
        const glm::mat4 R = glm::mat4_cast(SampleRotation(timeTicks));
        const glm::mat4 S = glm::scale(glm::mat4(1.0f), SampleScale(timeTicks));
        return T * R * S;
    }
};

struct AnimationClip {
    std::string name;
    float durationTicks = 0.0f;
    float ticksPerSecond = 25.0f;
    bool loop = true;
    std::unordered_map<std::string, BoneChannel> channels;

    bool IsValid() const { return durationTicks > 0.0f && !channels.empty(); }
};
