#ifndef ANIMATION_H
#define ANIMATION_H

// GLM's quaternion helpers are part of its experimental GTX extensions.
// This must be defined before any GLM GTX header is included.
#ifndef GLM_ENABLE_EXPERIMENTAL
#define GLM_ENABLE_EXPERIMENTAL
#endif

#include "model.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <unordered_map>

#include <assimp/Importer.hpp>
#include <assimp/config.h>
#include <assimp/scene.h>

class AnimationClip
{
private:
    Assimp::Importer importer;
    const aiScene* scene = nullptr;
    const aiAnimation* animation = nullptr;
    std::unordered_map<std::string, const aiNodeAnim*> channels;

    static aiVector3D SampleVector(
        const aiVectorKey* keys,
        unsigned int count,
        double time,
        const aiVector3D& fallback
    )
    {
        if (!keys || count == 0)
            return fallback;
        if (count == 1 || time <= keys[0].mTime)
            return keys[0].mValue;
        if (time >= keys[count - 1].mTime)
            return keys[count - 1].mValue;

        for (unsigned int i = 0; i + 1 < count; ++i)
        {
            if (time <= keys[i + 1].mTime)
            {
                const double span = keys[i + 1].mTime - keys[i].mTime;
                const float factor = static_cast<float>(
                    span > 0.0 ? (time - keys[i].mTime) / span : 0.0
                );
                return keys[i].mValue + factor * (keys[i + 1].mValue - keys[i].mValue);
            }
        }
        return keys[count - 1].mValue;
    }

    static aiQuaternion SampleQuaternion(
        const aiQuatKey* keys,
        unsigned int count,
        double time,
        const aiQuaternion& fallback
    )
    {
        if (!keys || count == 0)
            return fallback;
        if (count == 1 || time <= keys[0].mTime)
            return keys[0].mValue;
        if (time >= keys[count - 1].mTime)
            return keys[count - 1].mValue;

        for (unsigned int i = 0; i + 1 < count; ++i)
        {
            if (time <= keys[i + 1].mTime)
            {
                const double span = keys[i + 1].mTime - keys[i].mTime;
                const ai_real factor = static_cast<ai_real>(
                    span > 0.0 ? (time - keys[i].mTime) / span : 0.0
                );
                aiQuaternion result;
                aiQuaternion::Interpolate(result, keys[i].mValue, keys[i + 1].mValue, factor);
                result.Normalize();
                return result;
            }
        }
        return keys[count - 1].mValue;
    }

public:
    explicit AnimationClip(
        const std::string& path,
        const std::string& preferredAnimationName = "mixamo.com"
    )
    {
        // Must match Model::loadModel() so both copies of the same FBX have
        // compatible node hierarchies and local transform spaces.
        importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_PRESERVE_PIVOTS, false);

        const unsigned int flags = aiProcess_FlipUVs | aiProcess_LimitBoneWeights;
        scene = importer.ReadFile(path, flags);
        if (!scene || !scene->mRootNode)
        {
            std::cerr << "ANIMATION IMPORT FAILED: " << path << "\n"
                      << importer.GetErrorString() << std::endl;
            scene = nullptr;
            return;
        }

        if (scene->mNumAnimations == 0)
        {
            std::cerr << "NO ANIMATION FOUND IN: " << path << std::endl;
            return;
        }

        // Prefer the named Mixamo stack, but gracefully fall back to clip 0.
        unsigned int chosen = 0;
        if (!preferredAnimationName.empty())
        {
            for (unsigned int i = 0; i < scene->mNumAnimations; ++i)
            {
                const std::string name = scene->mAnimations[i]->mName.C_Str();
                if (name.find(preferredAnimationName) != std::string::npos)
                {
                    chosen = i;
                    break;
                }
            }
        }

        animation = scene->mAnimations[chosen];
        for (unsigned int i = 0; i < animation->mNumChannels; ++i)
        {
            const aiNodeAnim* channel = animation->mChannels[i];
            channels[channel->mNodeName.C_Str()] = channel;
        }

        std::cout << "\n========== ANIMATION CLIP =========="
                  << "\nFile: " << path
                  << "\nAvailable clips: " << scene->mNumAnimations
                  << "\nSelected clip index: " << chosen
                  << "\nClip name: " << animation->mName.C_Str()
                  << "\nDuration ticks: " << animation->mDuration
                  << "\nTicks per second: " << GetTicksPerSecond()
                  << "\nAnimation channels: " << animation->mNumChannels
                  << std::endl;
    }

    bool IsValid() const
    {
        return scene != nullptr && animation != nullptr;
    }

    double GetDurationTicks() const
    {
        return animation ? animation->mDuration : 0.0;
    }

    double GetTicksPerSecond() const
    {
        if (!animation || animation->mTicksPerSecond <= 0.0)
            return 30.0;
        return animation->mTicksPerSecond;
    }

    double GetDurationSeconds() const
    {
        const double rate = GetTicksPerSecond();
        return rate > 0.0 ? GetDurationTicks() / rate : 0.0;
    }

    unsigned int GetChannelCount() const
    {
        return animation ? animation->mNumChannels : 0;
    }

    std::string GetName() const
    {
        return animation ? animation->mName.C_Str() : std::string();
    }

    const aiNodeAnim* FindChannel(const std::string& nodeName) const
    {
        const auto found = channels.find(nodeName);
        return found == channels.end() ? nullptr : found->second;
    }

    static aiVector3D SamplePosition(
        const aiNodeAnim* channel,
        double time,
        const aiVector3D& fallback
    )
    {
        return channel
            ? SampleVector(channel->mPositionKeys, channel->mNumPositionKeys, time, fallback)
            : fallback;
    }

    static aiVector3D SampleScale(
        const aiNodeAnim* channel,
        double time,
        const aiVector3D& fallback
    )
    {
        return channel
            ? SampleVector(channel->mScalingKeys, channel->mNumScalingKeys, time, fallback)
            : fallback;
    }

    static aiQuaternion SampleRotation(
        const aiNodeAnim* channel,
        double time,
        const aiQuaternion& fallback
    )
    {
        return channel
            ? SampleQuaternion(channel->mRotationKeys, channel->mNumRotationKeys, time, fallback)
            : fallback;
    }
};

class BakedAnimator
{
private:
    Model& model;
    AnimationClip& clip;
    double currentTimeSeconds = 0.0;
    std::vector<glm::mat4> finalBoneMatrices;
    unsigned int matchedChannels = 0;
    float extraHeadYawDegrees = 0.0f;

    static void Decompose(
        const glm::mat4& matrix,
        glm::vec3& position,
        glm::quat& rotation,
        glm::vec3& scale
    )
    {
        position = glm::vec3(matrix[3]);

        // Extract the length of each basis column.
        scale.x = glm::length(glm::vec3(matrix[0]));
        scale.y = glm::length(glm::vec3(matrix[1]));
        scale.z = glm::length(glm::vec3(matrix[2]));

        glm::mat3 basis(1.0f);
        if (scale.x > 0.000001f) basis[0] = glm::vec3(matrix[0]) / scale.x;
        if (scale.y > 0.000001f) basis[1] = glm::vec3(matrix[1]) / scale.y;
        if (scale.z > 0.000001f) basis[2] = glm::vec3(matrix[2]) / scale.z;

        // FBX nodes can contain a reflection (negative scale). Using only
        // positive column lengths makes the basis left-handed, which cannot
        // be represented by a quaternion. Move that sign into one scale axis
        // before converting the basis to a quaternion.
        const float handedness = glm::dot(
            glm::cross(basis[0], basis[1]),
            basis[2]
        );

        if (handedness < 0.0f)
        {
            scale.x = -scale.x;
            basis[0] = -basis[0];
        }

        rotation = glm::normalize(glm::quat_cast(basis));
    }

    static glm::mat4 Compose(
        const glm::vec3& position,
        const glm::quat& rotation,
        const glm::vec3& scale
    )
    {
        glm::mat4 result(1.0f);
        result = glm::translate(result, position);
        result *= glm::mat4_cast(glm::normalize(rotation));
        result = glm::scale(result, scale);
        return result;
    }

    void CountMatchedChannels(const SkeletonNode& node)
    {
        if (clip.FindChannel(node.name))
            ++matchedChannels;
        for (const SkeletonNode& child : node.children)
            CountMatchedChannels(child);
    }

    void CalculateNode(
        const SkeletonNode& node,
        const glm::mat4& parentGlobal,
        double animationTime
    )
    {
        glm::mat4 localTransform = node.localTransform;
        const aiNodeAnim* channel = clip.FindChannel(node.name);

        if (channel &&
            (channel->mNumPositionKeys > 0 ||
             channel->mNumRotationKeys > 0 ||
             channel->mNumScalingKeys > 0))
        {
            glm::vec3 restPosition;
            glm::vec3 restScale;
            glm::quat restRotation;
            Decompose(node.localTransform, restPosition, restRotation, restScale);

            const aiVector3D defaultPosition(restPosition.x, restPosition.y, restPosition.z);
            const aiVector3D defaultScale(restScale.x, restScale.y, restScale.z);
            const aiQuaternion defaultRotation(
                restRotation.w, restRotation.x, restRotation.y, restRotation.z
            );

            const aiVector3D position = AnimationClip::SamplePosition(
                channel, animationTime, defaultPosition
            );
            const aiVector3D scale = AnimationClip::SampleScale(
                channel, animationTime, defaultScale
            );
            const aiQuaternion rotation = AnimationClip::SampleRotation(
                channel, animationTime, defaultRotation
            );

            localTransform = Compose(
                glm::vec3(position.x, position.y, position.z),
                glm::quat(rotation.w, rotation.x, rotation.y, rotation.z),
                glm::vec3(scale.x, scale.y, scale.z)
            );
        }

        // Optional cinematic head look layered on top of the clip. This is
        // intentionally limited to Joker's BakedAnimator; Batman's
        // BlendedAnimator is not changed. The offset is applied at the head
        // joint, so the neck/body hierarchy remains intact.
        if (node.name == "mixamorig:Head" && std::abs(extraHeadYawDegrees) > 0.001f)
        {
            glm::vec3 headPosition;
            glm::vec3 headScale;
            glm::quat headRotation;
            Decompose(localTransform, headPosition, headRotation, headScale);

            const float halfAngle = glm::radians(extraHeadYawDegrees) * 0.5f;
            const glm::quat headYaw(
                std::cos(halfAngle),
                0.0f,
                std::sin(halfAngle),
                0.0f
            );
            headRotation = glm::normalize(headRotation * headYaw);
            localTransform = Compose(headPosition, headRotation, headScale);
        }

        const glm::mat4 globalTransform = parentGlobal * localTransform;

        const auto bone = model.boneMapping.find(node.name);
        if (bone != model.boneMapping.end())
        {
            const int boneID = bone->second;
            if (boneID >= 0 && boneID < static_cast<int>(model.boneInfo.size()))
            {
                finalBoneMatrices[boneID] =
                    model.globalInverseTransform *
                    globalTransform *
                    model.boneInfo[boneID].offset;
            }
        }

        for (const SkeletonNode& child : node.children)
            CalculateNode(child, globalTransform, animationTime);
    }

public:
    BakedAnimator(Model& modelReference, AnimationClip& animationClip)
        : model(modelReference), clip(animationClip)
    {
        finalBoneMatrices.assign(model.boneInfo.size(), glm::mat4(1.0f));
        CountMatchedChannels(model.skeletonRoot);
        Update(0.0f);

        std::cout << "\n========== ANIMATOR =========="
                  << "\nModel bones: " << model.boneInfo.size()
                  << "\nAnimation channels: " << clip.GetChannelCount()
                  << "\nMatching animated hierarchy nodes: " << matchedChannels
                  << "\nAnimation duration: " << clip.GetDurationSeconds() << " seconds"
                  << "\n==============================" << std::endl;
    }

    void Update(float deltaTime)
    {
        if (!clip.IsValid() || model.boneInfo.empty())
            return;

        const double duration = clip.GetDurationSeconds();
        if (duration <= 0.0)
            return;

        currentTimeSeconds = std::fmod(
            currentTimeSeconds + std::max(0.0, static_cast<double>(deltaTime)),
            duration
        );
        const double animationTime = currentTimeSeconds * clip.GetTicksPerSecond();

        finalBoneMatrices.assign(model.boneInfo.size(), glm::mat4(1.0f));
        CalculateNode(model.skeletonRoot, glm::mat4(1.0f), animationTime);
    }

    const std::vector<glm::mat4>& GetFinalBoneMatrices() const
    {
        return finalBoneMatrices;
    }

    // Restart the active Joker clip at its first frame.
    void Reset()
    {
        currentTimeSeconds = 0.0;
        Update(0.0f);
    }

    // Small procedural head-look offset used during Joker's close-up.
    void SetHeadYawDegrees(float degrees)
    {
        extraHeadYawDegrees = std::clamp(degrees, -18.0f, 18.0f);
    }
};


// Blends two clips on the character's existing skeleton. Both clips are
// sampled in local TRS space before blending, avoiding matrix interpolation
// artifacts such as shearing or shrinking limbs.
class BlendedAnimator
{
private:
    Model& model;
    AnimationClip& idleClip;
    AnimationClip& walkClip;

    double idleTimeSeconds = 0.0;
    double walkTimeSeconds = 0.0;
    float walkBlend = 0.0f;
    bool wasWalkingRequested = false;

    std::vector<glm::mat4> finalBoneMatrices;
    unsigned int matchedIdleChannels = 0;
    unsigned int matchedWalkChannels = 0;

    static void Decompose(
        const glm::mat4& matrix,
        glm::vec3& position,
        glm::quat& rotation,
        glm::vec3& scale
    )
    {
        position = glm::vec3(matrix[3]);
        scale.x = glm::length(glm::vec3(matrix[0]));
        scale.y = glm::length(glm::vec3(matrix[1]));
        scale.z = glm::length(glm::vec3(matrix[2]));

        glm::mat3 basis(1.0f);
        if (scale.x > 0.000001f) basis[0] = glm::vec3(matrix[0]) / scale.x;
        if (scale.y > 0.000001f) basis[1] = glm::vec3(matrix[1]) / scale.y;
        if (scale.z > 0.000001f) basis[2] = glm::vec3(matrix[2]) / scale.z;
        rotation = glm::normalize(glm::quat_cast(basis));
    }

    static glm::mat4 Compose(
        const glm::vec3& position,
        const glm::quat& rotation,
        const glm::vec3& scale
    )
    {
        glm::mat4 result(1.0f);
        result = glm::translate(result, position);
        result *= glm::mat4_cast(glm::normalize(rotation));
        result = glm::scale(result, scale);
        return result;
    }

    static glm::mat4 SampleLocalTransform(
        const SkeletonNode& node,
        const AnimationClip& clip,
        double animationTime
    )
    {
        if (!clip.IsValid())
            return node.localTransform;

        const aiNodeAnim* channel = clip.FindChannel(node.name);
        if (!channel)
            return node.localTransform;

        glm::vec3 restPosition;
        glm::vec3 restScale;
        glm::quat restRotation;
        Decompose(node.localTransform, restPosition, restRotation, restScale);

        const aiVector3D defaultPosition(restPosition.x, restPosition.y, restPosition.z);
        const aiVector3D defaultScale(restScale.x, restScale.y, restScale.z);
        const aiQuaternion defaultRotation(
            restRotation.w, restRotation.x, restRotation.y, restRotation.z
        );

        const aiVector3D position = AnimationClip::SamplePosition(
            channel, animationTime, defaultPosition
        );
        const aiVector3D scale = AnimationClip::SampleScale(
            channel, animationTime, defaultScale
        );
        const aiQuaternion rotation = AnimationClip::SampleRotation(
            channel, animationTime, defaultRotation
        );

        return Compose(
            glm::vec3(position.x, position.y, position.z),
            glm::quat(rotation.w, rotation.x, rotation.y, rotation.z),
            glm::vec3(scale.x, scale.y, scale.z)
        );
    }

    void CountMatchedChannels(
        const SkeletonNode& node,
        const AnimationClip& clip,
        unsigned int& count
    )
    {
        if (clip.FindChannel(node.name))
            ++count;
        for (const SkeletonNode& child : node.children)
            CountMatchedChannels(child, clip, count);
    }

    void CalculateNode(
        const SkeletonNode& node,
        const glm::mat4& parentGlobal,
        double idleAnimationTime,
        double walkAnimationTime
    )
    {
        const glm::mat4 idleLocal = SampleLocalTransform(
            node, idleClip, idleAnimationTime
        );

        glm::mat4 localTransform = idleLocal;

        if (walkClip.IsValid() && walkBlend > 0.0001f)
        {
            const glm::mat4 walkLocal = SampleLocalTransform(
                node, walkClip, walkAnimationTime
            );

            glm::vec3 idlePosition, idleScale;
            glm::quat idleRotation;
            glm::vec3 walkPosition, walkScale;
            glm::quat walkRotation;

            Decompose(idleLocal, idlePosition, idleRotation, idleScale);
            Decompose(walkLocal, walkPosition, walkRotation, walkScale);
            if(node.name=="timfoxbatman_1_legendary") walkPosition.z=idlePosition.z;

            const glm::vec3 blendedPosition = glm::mix(
                idlePosition, walkPosition, walkBlend
            );
            const glm::vec3 blendedScale = glm::mix(
                idleScale, walkScale, walkBlend
            );
            const glm::quat blendedRotation = glm::normalize(
                glm::slerp(idleRotation, walkRotation, walkBlend)
            );

            localTransform = Compose(
                blendedPosition, blendedRotation, blendedScale
            );
        }

        const glm::mat4 globalTransform = parentGlobal * localTransform;

        const auto bone = model.boneMapping.find(node.name);
        if (bone != model.boneMapping.end())
        {
            const int boneID = bone->second;
            if (boneID >= 0 && boneID < static_cast<int>(model.boneInfo.size()))
            {
                finalBoneMatrices[boneID] =
                    model.globalInverseTransform *
                    globalTransform *
                    model.boneInfo[boneID].offset;
            }
        }

        for (const SkeletonNode& child : node.children)
        {
            CalculateNode(
                child, globalTransform, idleAnimationTime, walkAnimationTime
            );
        }
    }

public:
    BlendedAnimator(
        Model& modelReference,
        AnimationClip& idleAnimation,
        AnimationClip& walkAnimation
    )
        : model(modelReference), idleClip(idleAnimation), walkClip(walkAnimation)
    {
        finalBoneMatrices.assign(model.boneInfo.size(), glm::mat4(1.0f));

        CountMatchedChannels(model.skeletonRoot, idleClip, matchedIdleChannels);
        CountMatchedChannels(model.skeletonRoot, walkClip, matchedWalkChannels);

        Update(0.0f, false);

        std::cout << "\n========== BLENDED ANIMATOR =========="
                  << "\nModel bones: " << model.boneInfo.size()
                  << "\nIdle clip: " << idleClip.GetName()
                  << " (" << idleClip.GetDurationSeconds() << " s)"
                  << "\nIdle matched nodes: " << matchedIdleChannels
                  << "\nWalking clip: " << (walkClip.IsValid() ? walkClip.GetName() : "NOT LOADED")
                  << " (" << walkClip.GetDurationSeconds() << " s)"
                  << "\nWalking matched nodes: " << matchedWalkChannels
                  << "\n======================================" << std::endl;

        if (walkClip.IsValid() && matchedWalkChannels == 0)
        {
            std::cerr << "WARNING: Walking clip loaded, but no animated node names "
                         "matched Batman's skeleton. Idle will remain active."
                      << std::endl;
        }
    }

    void Update(float deltaTime, bool walkingRequested)
    {
        if (!idleClip.IsValid() || model.boneInfo.empty())
            return;

        const double safeDelta = std::max(0.0, static_cast<double>(deltaTime));

        const double idleDuration = idleClip.GetDurationSeconds();
        if (idleDuration > 0.0)
        {
            idleTimeSeconds = std::fmod(
                idleTimeSeconds + safeDelta, idleDuration
            );
        }

        if (walkingRequested && !wasWalkingRequested)
            walkTimeSeconds = 0.0;

        if (walkClip.IsValid() && (walkingRequested || walkBlend > 0.001f))
        {
            const double walkDuration = walkClip.GetDurationSeconds();
            if (walkDuration > 0.0)
            {
                walkTimeSeconds = std::fmod(
                    walkTimeSeconds + safeDelta, walkDuration
                );
            }
        }

        wasWalkingRequested = walkingRequested;

        const float targetBlend =
            (walkingRequested && walkClip.IsValid() && matchedWalkChannels > 0)
                ? 1.0f
                : 0.0f;

        constexpr float crossFadeSpeed = 5.0f;
        const float blendStep = crossFadeSpeed * static_cast<float>(safeDelta);
        if (walkBlend < targetBlend)
            walkBlend = std::min(targetBlend, walkBlend + blendStep);
        else if (walkBlend > targetBlend)
            walkBlend = std::max(targetBlend, walkBlend - blendStep);

        const double idleAnimationTime =
            idleTimeSeconds * idleClip.GetTicksPerSecond();
        const double walkAnimationTime =
            walkTimeSeconds * walkClip.GetTicksPerSecond();

        finalBoneMatrices.assign(model.boneInfo.size(), glm::mat4(1.0f));
        CalculateNode(
            model.skeletonRoot,
            glm::mat4(1.0f),
            idleAnimationTime,
            walkAnimationTime
        );
    }

    const std::vector<glm::mat4>& GetFinalBoneMatrices() const
    {
        return finalBoneMatrices;
    }

    float GetWalkBlend() const
    {
        return walkBlend;
    }
};


#endif // ANIMATION_H
