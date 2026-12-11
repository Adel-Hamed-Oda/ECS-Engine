#include "core/inbuilt/systems/AnimatorSystem.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include "core/global/EngineTime.h"
#include "core/inbuilt/components/Animator.h"

namespace {

bool EvaluateCondition(const Animator& anim, const AnimatorCondition& cond) {
    auto it = anim.parameters.find(cond.paramName);
    if (it == anim.parameters.end()) return false;
    const AnimatorParam& p = it->second;

    if (cond.op == AnimatorConditionOp::Trigger || p.type == AnimatorParamType::Trigger) {
        return p.boolVal;
    }

    switch (p.type) {
        case AnimatorParamType::Bool:
            return (cond.op == AnimatorConditionOp::NotEquals)
                ? (p.boolVal != cond.boolValue)
                : (p.boolVal == cond.boolValue);
        case AnimatorParamType::Float:
            if (cond.op == AnimatorConditionOp::Greater) return p.floatVal > cond.floatValue;
            if (cond.op == AnimatorConditionOp::Less) return p.floatVal < cond.floatValue;
            if (cond.op == AnimatorConditionOp::NotEquals) return std::abs(p.floatVal - cond.floatValue) > 1e-4f;
            return std::abs(p.floatVal - cond.floatValue) <= 1e-4f;
        case AnimatorParamType::Int:
            if (cond.op == AnimatorConditionOp::Greater) return p.intVal > cond.intValue;
            if (cond.op == AnimatorConditionOp::Less) return p.intVal < cond.intValue;
            if (cond.op == AnimatorConditionOp::NotEquals) return p.intVal != cond.intValue;
            return p.intVal == cond.intValue;
        default:
            return false;
    }
}

void AdvanceClipTime(const AnimatorState& state, float& timeTicks, float dt, float globalSpeed) {
    if (!state.clip || !state.clip->IsValid()) return;
    const float tps = (state.clip->ticksPerSecond > 0.0f) ? state.clip->ticksPerSecond : 25.0f;
    timeTicks += dt * tps * state.speed * globalSpeed;

    if (state.loop) {
        timeTicks = std::fmod(timeTicks, state.clip->durationTicks);
        if (timeTicks < 0.0f) timeTicks += state.clip->durationTicks;
    } else {
        timeTicks = std::clamp(timeTicks, 0.0f, state.clip->durationTicks);
    }
}

glm::mat4 SampleBlendedNodeTransform(
    const SkeletonNode& node,
    const AnimationClip* curClip,
    float curTime,
    const AnimationClip* prevClip,
    float prevTime,
    float blendAlpha
) {
    const BoneChannel* curCh = nullptr;
    if (curClip) {
        auto it = curClip->channels.find(node.name);
        if (it != curClip->channels.end()) curCh = &it->second;
    }

    const BoneChannel* prevCh = nullptr;
    if (prevClip && blendAlpha < 0.999f) {
        auto it = prevClip->channels.find(node.name);
        if (it != prevClip->channels.end()) prevCh = &it->second;
    }

    if (curCh && prevCh) {
        const glm::vec3 pos = glm::mix(prevCh->SamplePosition(prevTime), curCh->SamplePosition(curTime), blendAlpha);
        const glm::quat rot = glm::normalize(glm::slerp(prevCh->SampleRotation(prevTime), curCh->SampleRotation(curTime), blendAlpha));
        const glm::vec3 scl = glm::mix(prevCh->SampleScale(prevTime), curCh->SampleScale(curTime), blendAlpha);
        return glm::translate(glm::mat4(1.0f), pos) * glm::mat4_cast(rot) * glm::scale(glm::mat4(1.0f), scl);
    }

    if (curCh) {
        return curCh->Evaluate(curTime);
    }
    if (prevCh && blendAlpha < 0.5f) {
        return prevCh->Evaluate(prevTime);
    }
    return node.localTransform;
}

void ComputeBoneTransforms(
    const SkeletonData& skeleton,
    const SkeletonNode& node,
    const glm::mat4& parentTransform,
    const AnimationClip* curClip,
    float curTime,
    const AnimationClip* prevClip,
    float prevTime,
    float blendAlpha,
    std::vector<glm::mat4>& outBones
) {
    const glm::mat4 localMat = SampleBlendedNodeTransform(node, curClip, curTime, prevClip, prevTime, blendAlpha);
    const glm::mat4 globalMat = parentTransform * localMat;

    auto boneIt = skeleton.boneMap.find(node.name);
    if (boneIt != skeleton.boneMap.end()) {
        const int id = boneIt->second.id;
        if (id >= 0 && id < static_cast<int>(outBones.size())) {
            outBones[static_cast<size_t>(id)] = skeleton.globalInverseTransform * globalMat * boneIt->second.offsetMatrix;
        }
    }

    for (const SkeletonNode& child : node.children) {
        ComputeBoneTransforms(skeleton, child, globalMat, curClip, curTime, prevClip, prevTime, blendAlpha, outBones);
    }
}

} // namespace

void AnimatorSystem::apply(Registry& registry) {
    const float dt = std::min(Time::deltaTime, 0.05f);
    if (dt <= 0.0f) return;

    registry.ForEach<Animator>([dt](Entity, Animator& anim) {
        if (!anim.enabled || anim.m_currentState.empty()) return;

        // 1. Evaluate state machine transitions (matching current state or "*" AnyState)
        for (const AnimatorTransition& tr : anim.transitions) {
            if (tr.toState == anim.m_currentState || !anim.states.contains(tr.toState)) continue;
            if (tr.fromState != "*" && tr.fromState != anim.m_currentState) continue;

            if (tr.hasExitTime && anim.GetNormalizedTime() < tr.exitTime) continue;

            bool allMet = true;
            for (const AnimatorCondition& cond : tr.conditions) {
                if (!EvaluateCondition(anim, cond)) {
                    allMet = false;
                    break;
                }
            }

            if (allMet) {
                for (const AnimatorCondition& cond : tr.conditions) {
                    if (cond.op == AnimatorConditionOp::Trigger) {
                        anim.ResetTrigger(cond.paramName);
                    }
                }
                anim.Play(tr.toState, tr.blendDuration);
                break;
            }
        }

        // 2. Advance active & blending clip times
        auto curIt = anim.states.find(anim.m_currentState);
        if (curIt == anim.states.end()) return;
        const AnimatorState& curState = curIt->second;
        AdvanceClipTime(curState, anim.m_currentTimeTicks, dt, anim.speed);

        const AnimationClip* prevClip = nullptr;
        float blendAlpha = 1.0f;
        if (!anim.m_previousState.empty() && anim.m_blendDuration > 1e-4f) {
            anim.m_blendElapsed += dt;
            blendAlpha = std::clamp(anim.m_blendElapsed / anim.m_blendDuration, 0.0f, 1.0f);
            if (blendAlpha >= 1.0f) {
                anim.m_previousState.clear();
            } else {
                auto prevIt = anim.states.find(anim.m_previousState);
                if (prevIt != anim.states.end()) {
                    AdvanceClipTime(prevIt->second, anim.m_previousTimeTicks, dt, anim.speed);
                    prevClip = prevIt->second.clip.get();
                }
            }
        }

        // 3. Evaluate final skeleton bone matrices
        if (!anim.skeleton || !anim.skeleton->IsValid() || !anim.boneMatrices) return;

        if (anim.boneMatrices->size() < MAX_SKELETON_BONES) {
            anim.boneMatrices->assign(MAX_SKELETON_BONES, glm::mat4(1.0f));
        }

        const AnimationClip* curClip = curState.clip.get();
        if (!curClip && !prevClip) {
            std::fill(anim.boneMatrices->begin(), anim.boneMatrices->end(), glm::mat4(1.0f));
            return;
        }

        ComputeBoneTransforms(
            *anim.skeleton,
            anim.skeleton->rootNode,
            glm::mat4(1.0f),
            curClip,
            anim.m_currentTimeTicks,
            prevClip,
            anim.m_previousTimeTicks,
            blendAlpha,
            *anim.boneMatrices
        );
    });
}
