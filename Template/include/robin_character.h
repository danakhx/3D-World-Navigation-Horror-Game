
#ifndef ROBIN_CHARACTER_H
#define ROBIN_CHARACTER_H

#include "animation.h"
#include <vector>
#include <string>
#include <iostream>
#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class RobinCharacter
{
private:
    // Robin's model and animation.
    Model model;
    AnimationClip dyingClip;
    BakedAnimator animator;

    // Robin gets his own GPU bone resources.
    GLuint boneBuffer = 0;
    GLuint boneTexture = 0;

    bool valid = false;

    // Temporary placement in Room 2.
    // We will fine-tune these after seeing him in the room.
    glm::vec3 position = glm::vec3(3.0f, 0.0f, 3.0f);
    float yawDegrees = 0.0f;
    float targetHeight = 1.85f;

    glm::mat4 GetTransform() const
    {
        if (!model.hasBounds)
            return glm::mat4(1.0f);

        glm::vec3 dimensions = model.boundsMax - model.boundsMin;

        if (dimensions.y <= 0.0001f)
            return glm::mat4(1.0f);

        // Convert the imported model dimensions to a realistic height.
        float scale = targetHeight / dimensions.y;

        glm::vec3 center =
            (model.boundsMin + model.boundsMax) * 0.5f;

        float lift =
            (center.y - model.boundsMin.y) * scale;

        glm::mat4 transform(1.0f);

        transform = glm::translate(
            transform,
            position + glm::vec3(0.0f, lift, 0.0f)
        );

        transform = glm::rotate(
            transform,
            glm::radians(yawDegrees),
            glm::vec3(0.0f, 1.0f, 0.0f)
        );

        transform = glm::scale(
            transform,
            glm::vec3(scale)
        );

        transform = glm::translate(
            transform,
            -center
        );

        return transform;
    }

    void CreateBoneBuffer()
    {
        const auto& matrices = animator.GetFinalBoneMatrices();

        if (matrices.empty())
            return;

        GLsizeiptr bufferSize = static_cast<GLsizeiptr>(
            matrices.size() * sizeof(glm::mat4)
        );

        glGenBuffers(1, &boneBuffer);

        glBindBuffer(GL_TEXTURE_BUFFER, boneBuffer);

        glBufferData(
            GL_TEXTURE_BUFFER,
            bufferSize,
            matrices.data(),
            GL_DYNAMIC_DRAW
        );

        glGenTextures(1, &boneTexture);

        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_BUFFER, boneTexture);

        glTexBuffer(
            GL_TEXTURE_BUFFER,
            GL_RGBA32F,
            boneBuffer
        );

        glActiveTexture(GL_TEXTURE0);
        glBindBuffer(GL_TEXTURE_BUFFER, 0);
    }

public:
    explicit RobinCharacter(const std::string& modelPath)
        : model(modelPath),
          dyingClip(modelPath),
          animator(model, dyingClip)
    {
        if (model.meshes.empty() ||
            model.boneInfo.empty() ||
            !dyingClip.IsValid())
        {
            std::cerr << "ROBIN SETUP FAILED. Check his model and animation.\n";
            return;
        }

        CreateBoneBuffer();

        if (boneBuffer == 0 || boneTexture == 0)
        {
            std::cerr << "ROBIN GPU BONE BUFFER CREATION FAILED.\n";
            return;
        }

        valid = true;

        std::cout << "\n========== ROBIN CHARACTER READY =========="
                  << "\nMeshes: " << model.meshes.size()
                  << "\nWeighted bones: " << model.boneInfo.size()
                  << "\nAnimation: " << dyingClip.GetName()
                  << "\nAnimation duration: "
                  << dyingClip.GetDurationSeconds() << " seconds"
                  << "\n============================================"
                  << std::endl;
    }

    bool IsValid() const
    {
        return valid;
    }

    

    void Draw(Shader& shader)
{
    if (!valid)
        return;

    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_BUFFER, boneTexture);
    glActiveTexture(GL_TEXTURE0);

    shader.setInt("boneMatrices", 2);
    shader.setBool("useSkinning", true);
    shader.setFloat("uvScale", 1.0f);
    shader.setMat4("model", GetTransform());

    model.Draw(shader);

    shader.setBool("useSkinning", false);
}

    void SetPosition(const glm::vec3& newPosition)
    {
        position = newPosition;
    }

    void SetYaw(float degrees)
    {
        yawDegrees = degrees;
    }

    void Shutdown()
    {
        if (boneTexture != 0)
        {
            glDeleteTextures(1, &boneTexture);
            boneTexture = 0;
        }

        if (boneBuffer != 0)
        {
            glDeleteBuffers(1, &boneBuffer);
            boneBuffer = 0;
        }

        valid = false;
    }
};

#endif
