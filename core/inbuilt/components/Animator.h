#pragma once

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include <glm/glm.hpp>

#include "core/asset_management/ModelLoader/ModelData.h"
#include "core/asset_management/ModelLoader/ModelLoader.h"
#include "core/inbuilt/components/AnimationData.h"

enum class AnimatorParamType {
    Bool = 0,
    Float = 1,
    Int = 2,
    Trigger = 3
};

struct AnimatorParam {
    AnimatorParamType type = AnimatorParamType::Bool;
    bool boolVal = false;
    float floatVal = 0.0f;
    int intVal = 0;
};

enum class AnimatorConditionOp {
    Equals = 0,
    NotEquals = 1,
    Greater = 2,
    Less = 3,
    Trigger = 4
};

struct AnimatorCondition {
    std::string paramName;
    AnimatorConditionOp op = AnimatorConditionOp::Equals;
    bool boolValue = true;
    float floatValue = 0.0f;
    int intValue = 0;

    static AnimatorCondition Bool(const std::string& param, bool expected) {
        AnimatorCondition c;
        c.paramName = param;
        c.op = AnimatorConditionOp::Equals;
        c.boolValue = expected;
        return c;
    }

    static AnimatorCondition FloatGreater(const std::string& param, float threshold) {
        AnimatorCondition c;
        c.paramName = param;
        c.op = AnimatorConditionOp::Greater;
        c.floatValue = threshold;
        return c;
    }

    static AnimatorCondition FloatLess(const std::string& param, float threshold) {
        AnimatorCondition c;
        c.paramName = param;
        c.op = AnimatorConditionOp::Less;
        c.floatValue = threshold;
        return c;
    }

    static AnimatorCondition IntEquals(const std::string& param, int expected) {
        AnimatorCondition c;
        c.paramName = param;
        c.op = AnimatorConditionOp::Equals;
        c.intValue = expected;
        return c;
    }

    static AnimatorCondition Trigger(const std::string& param) {
        AnimatorCondition c;
        c.paramName = param;
        c.op = AnimatorConditionOp::Trigger;
        return c;
    }
};

struct AnimatorState {
    std::string name;
    std::shared_ptr<AnimationClip> clip;
    float speed = 1.0f;
    bool loop = true;
};

struct AnimatorTransition {
    std::string fromState; // Use "*" for Unity-style Any State transitions
    std::string toState;
    std::vector<AnimatorCondition> conditions;
    float blendDuration = 0.15f;
    bool hasExitTime = false;
    float exitTime = 0.9f; // Normalized [0, 1] clip progress
};

class AnimatorSystem;

struct Animator {
    friend class AnimatorSystem;

public:
    bool enabled = true;
    float speed = 1.0f;

    std::shared_ptr<SkeletonData> skeleton;
    std::shared_ptr<std::vector<glm::mat4>> boneMatrices;

    std::unordered_map<std::string, AnimatorState> states;
    std::vector<AnimatorTransition> transitions;
    std::unordered_map<std::string, AnimatorParam> parameters;

    Animator()
        : boneMatrices(std::make_shared<std::vector<glm::mat4>>(MAX_SKELETON_BONES, glm::mat4(1.0f))) {}

    explicit Animator(std::shared_ptr<SkeletonData> skel)
        : skeleton(std::move(skel)),
          boneMatrices(std::make_shared<std::vector<glm::mat4>>(MAX_SKELETON_BONES, glm::mat4(1.0f))) {}

    void LoadFromModel(const ModelData& model) {
        if (model.skeleton) {
            skeleton = model.skeleton;
        }
        for (const auto& clip : model.animations) {
            if (clip && clip->IsValid()) {
                AddState(clip->name, clip, 1.0f, clip->loop);
                if (m_currentState.empty()) {
                    m_currentState = clip->name;
                }
            }
        }
    }

    void AddState(const std::string& name, std::shared_ptr<AnimationClip> clip, float stateSpeed = 1.0f, bool loop = true) {
        AnimatorState st;
        st.name = name;
        st.clip = std::move(clip);
        st.speed = stateSpeed;
        st.loop = loop;
        states[name] = std::move(st);
        if (m_currentState.empty()) {
            m_currentState = name;
        }
    }

    bool AddStateFromFile(
        const std::string& name,
        const std::string& fbxPath,
        size_t clipIndex = 0,
        float stateSpeed = 1.0f,
        bool loop = true
    ) {
        auto clips = ModelLoader::LoadAnimations(fbxPath);
        if (clipIndex < clips.size() && clips[clipIndex] && clips[clipIndex]->IsValid()) {
            AddState(name, clips[clipIndex], stateSpeed, loop);
            return true;
        }
        // Still register the state cleanly (with null clip) so state machine transitions remain valid
        AddState(name, nullptr, stateSpeed, loop);
        return false;
    }

    void SetDefaultState(const std::string& name) {
        if (states.contains(name)) {
            m_currentState = name;
            m_currentTimeTicks = 0.0f;
            m_previousState.clear();
            m_blendElapsed = 0.0f;
            m_blendDuration = 0.0f;
        }
    }

    void Play(const std::string& stateName, float blendDurationSec = 0.15f) {
        if (!states.contains(stateName) || stateName == m_currentState) return;
        m_previousState = m_currentState;
        m_previousTimeTicks = m_currentTimeTicks;
        m_currentState = stateName;
        m_currentTimeTicks = 0.0f;
        m_blendDuration = std::max(0.0f, blendDurationSec);
        m_blendElapsed = 0.0f;
    }

    void AddTransition(
        const std::string& fromState,
        const std::string& toState,
        std::vector<AnimatorCondition> conditions,
        float blendDurationSec = 0.15f,
        bool hasExitTime = false,
        float exitTime = 0.9f
    ) {
        AnimatorTransition tr;
        tr.fromState = fromState;
        tr.toState = toState;
        tr.conditions = std::move(conditions);
        tr.blendDuration = std::max(0.0f, blendDurationSec);
        tr.hasExitTime = hasExitTime;
        tr.exitTime = std::clamp(exitTime, 0.0f, 1.0f);
        transitions.push_back(std::move(tr));
    }

    void SetBool(const std::string& name, bool value) {
        auto& p = parameters[name];
        p.type = AnimatorParamType::Bool;
        p.boolVal = value;
    }

    void SetFloat(const std::string& name, float value) {
        auto& p = parameters[name];
        p.type = AnimatorParamType::Float;
        p.floatVal = value;
    }

    void SetInt(const std::string& name, int value) {
        auto& p = parameters[name];
        p.type = AnimatorParamType::Int;
        p.intVal = value;
    }

    void SetTrigger(const std::string& name) {
        auto& p = parameters[name];
        p.type = AnimatorParamType::Trigger;
        p.boolVal = true;
    }

    void ResetTrigger(const std::string& name) {
        auto it = parameters.find(name);
        if (it != parameters.end() && it->second.type == AnimatorParamType::Trigger) {
            it->second.boolVal = false;
        }
    }

    bool GetBool(const std::string& name, bool fallback = false) const {
        auto it = parameters.find(name);
        return (it != parameters.end()) ? it->second.boolVal : fallback;
    }

    float GetFloat(const std::string& name, float fallback = 0.0f) const {
        auto it = parameters.find(name);
        return (it != parameters.end()) ? it->second.floatVal : fallback;
    }

    int GetInt(const std::string& name, int fallback = 0) const {
        auto it = parameters.find(name);
        return (it != parameters.end()) ? it->second.intVal : fallback;
    }

    const std::string& GetCurrentStateName() const { return m_currentState; }
    float GetNormalizedTime() const {
        auto it = states.find(m_currentState);
        if (it == states.end() || !it->second.clip || it->second.clip->durationTicks <= 1e-5f) {
            return 0.0f;
        }
        return std::clamp(m_currentTimeTicks / it->second.clip->durationTicks, 0.0f, 1.0f);
    }

private:
    std::string m_currentState;
    std::string m_previousState;
    float m_currentTimeTicks = 0.0f;
    float m_previousTimeTicks = 0.0f;
    float m_blendElapsed = 0.0f;
    float m_blendDuration = 0.0f;
};
