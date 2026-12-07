#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <iostream>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "shader.h"
#include "model.h"
#include "animation.h"
#include "JokerCinematic.h"
#include "scene.h"

namespace
{
    float gCameraDistance = 4.5f;
    constexpr float kTargetCharacterHeight = 1.85f;

    void ScrollCallback(GLFWwindow*, double, double yOffset)
    {
        gCameraDistance = std::clamp(
            gCameraDistance - static_cast<float>(yOffset) * 0.25f,
            2.0f,
            8.0f
        );
    }

    void FramebufferSizeCallback(GLFWwindow*, int width, int height)
    {
        glViewport(0, 0, width, height);
    }

    glm::mat4 BuildCharacterTransform(const Model& character)
    {
        if (!character.hasBounds)
            return glm::mat4(1.0f);

        const glm::vec3 extent = character.boundsMax - character.boundsMin;
        glm::mat4 axisCorrection(1.0f);

        // Mixamo FBX is normally Y-up. If the imported vertex bounds show
        // another axis is clearly the height axis, rotate that axis to Y-up.
        if (extent.z > extent.y * 1.05f && extent.z > extent.x)
        {
            axisCorrection = glm::rotate(
                glm::mat4(1.0f), glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f)
            );
            std::cout << "Detected Z-up geometry; applying Z-up to Y-up conversion.\n";
        }
        else if (extent.x > extent.y * 1.05f && extent.x > extent.z)
        {
            axisCorrection = glm::rotate(
                glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f)
            );
            std::cout << "Detected X-up geometry; applying X-up to Y-up conversion.\n";
        }
        else
        {
            std::cout << "Detected Y-up geometry; no axis conversion needed.\n";
        }

        glm::vec3 correctedMin(FLT_MAX);
        glm::vec3 correctedMax(-FLT_MAX);

        for (int x = 0; x < 2; ++x)
        for (int y = 0; y < 2; ++y)
        for (int z = 0; z < 2; ++z)
        {
            const glm::vec3 corner(
                x ? character.boundsMax.x : character.boundsMin.x,
                y ? character.boundsMax.y : character.boundsMin.y,
                z ? character.boundsMax.z : character.boundsMin.z
            );
            const glm::vec3 corrected = glm::vec3(axisCorrection * glm::vec4(corner, 1.0f));
            correctedMin = glm::min(correctedMin, corrected);
            correctedMax = glm::max(correctedMax, corrected);
        }

        const glm::vec3 correctedSize = correctedMax - correctedMin;
        if (correctedSize.y <= 0.0001f)
        {
            std::cerr << "WARNING: Character bounds have no usable height; using unit scale.\n";
            return axisCorrection;
        }

        const float scale = kTargetCharacterHeight / correctedSize.y;
        const glm::vec3 center = (correctedMin + correctedMax) * 0.5f;
        const float liftToGround = (center.y - correctedMin.y) * scale;

        std::cout << "Character auto-scale: " << scale
                  << " | target height: " << kTargetCharacterHeight
                  << " | imported dimensions: "
                  << extent.x << ", " << extent.y << ", " << extent.z
                  << std::endl;

        return glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, liftToGround, 0.0f)) *
               glm::scale(glm::mat4(1.0f), glm::vec3(scale)) *
               glm::translate(glm::mat4(1.0f), -center) *
               axisCorrection;
    }
}

int main()
{
    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW.\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1200, 800, "Asylum Horror - Batman Player Movement", nullptr, nullptr);
    if (!window)
    {
        std::cerr << "Failed to create GLFW window.\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);
    glfwSetScrollCallback(window, ScrollCallback);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
    {
        std::cerr << "Failed to initialize GLAD.\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    int framebufferWidth = 0;
    int framebufferHeight = 0;
    glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
    glViewport(0, 0, framebufferWidth, framebufferHeight);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glfwSwapInterval(1);

    Shader shader(
        RESOURCES_DIR "model.vert",
        RESOURCES_DIR "model.frag"
    );

    const std::string characterPath =
        RESOURCES_DIR "models/batman_legendary/source/Batman_Standing_Idle.fbx";

    Model batman(characterPath);
    const std::string walkingPath =
        RESOURCES_DIR "models/batman_legendary/animations/Walking.fbx";

    AnimationClip standingIdle(characterPath, "mixamo.com");
    AnimationClip walkingAnimation(walkingPath, "mixamo.com");

    if (batman.meshes.empty() || batman.boneInfo.empty() || !standingIdle.IsValid())
    {
        std::cerr << "\nBATMAN SETUP FAILED. Check the model/animation import messages above.\n";
        std::cerr << "Expected model: " << characterPath << "\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    if (!walkingAnimation.IsValid())
    {
        std::cerr << "\nWARNING: Walking clip could not be loaded. "
                     "Batman will still run the Standing Idle animation.\n"
                  << "Expected walking clip: " << walkingPath << "\n";
    }

    BlendedAnimator animator(batman, standingIdle, walkingAnimation);
    const glm::mat4 characterTransform = BuildCharacterTransform(batman);
    // Joker character and idle animation.
    const std::string jokerPath =
        RESOURCES_DIR "models/joker/source/Happy Idle.fbx";

    JokerCinematic joker(jokerPath);
    const glm::mat4 jokerCharacterTransform =
    joker.IsValid()
        ? BuildCharacterTransform(joker.GetModel())
        : glm::mat4(1.0f);

    if (!joker.IsValid())
    {
        std::cerr << "JOKER SETUP FAILED. Check the FBX import messages above.\n";
    }

    Scene1 scene1;
    // Bone matrices use texture unit 2. Units 0 and 1 are reserved for the
    // diffuse and emissive 2D textures used by each material.
    GLuint boneBuffer = 0;
    GLuint boneTexture = 0;
    GLuint jokerBoneBuffer = 0;
    GLuint jokerBoneTexture = 0;

    const auto& initialMatrices = animator.GetFinalBoneMatrices();
    const GLsizeiptr boneBufferBytes = static_cast<GLsizeiptr>(
        initialMatrices.size() * sizeof(glm::mat4)
    );

    glGenBuffers(1, &boneBuffer);
    glBindBuffer(GL_TEXTURE_BUFFER, boneBuffer);
    glBufferData(
        GL_TEXTURE_BUFFER,
        boneBufferBytes,
        initialMatrices.data(),
        GL_DYNAMIC_DRAW
    );

    glGenTextures(1, &boneTexture);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_BUFFER, boneTexture);
    glTexBuffer(GL_TEXTURE_BUFFER, GL_RGBA32F, boneBuffer);
    glActiveTexture(GL_TEXTURE0);
    glBindBuffer(GL_TEXTURE_BUFFER, 0);
    if (joker.IsValid())
    {
        const auto& jokerMatrices = joker.GetBoneMatrices();

        const GLsizeiptr jokerBufferBytes =
            static_cast<GLsizeiptr>(
                jokerMatrices.size() * sizeof(glm::mat4)
            );

        glGenBuffers(1, &jokerBoneBuffer);
        glBindBuffer(GL_TEXTURE_BUFFER, jokerBoneBuffer);

        glBufferData(
            GL_TEXTURE_BUFFER,
            jokerBufferBytes,
            jokerMatrices.data(),
            GL_DYNAMIC_DRAW
        );

        glGenTextures(1, &jokerBoneTexture);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_BUFFER, jokerBoneTexture);

        glTexBuffer(
            GL_TEXTURE_BUFFER,
            GL_RGBA32F,
            jokerBoneBuffer
        );

        glActiveTexture(GL_TEXTURE0);
        glBindBuffer(GL_TEXTURE_BUFFER, 0);
    }

    shader.use();
    shader.setInt("boneMatrices", 2);
    shader.setInt("texture_diffuse1", 0);
    shader.setInt("texture_emissive1", 1);

    std::cout << "\nBATMAN IDLE + WALKING TEST READY"
              << "\n  Character: " << characterPath
              << "\n  Walking clip: " << walkingPath
              << "\n  Mesh pieces: " << batman.meshes.size()
              << "\n  Weighted bones: " << batman.boneInfo.size()
              << "\n  Idle animation: " << standingIdle.GetName()
              << "\n  Walking animation: "
              << (walkingAnimation.IsValid() ? walkingAnimation.GetName() : "unavailable")
              << "\n  Animation system: Walking while moving, Idle when stopped"
              << std::endl;

    // Player-controller state. The temporary square boundary gives this
    // movement test a defined play area until the imported asylum scenes exist.
    glm::vec3 playerPosition(0.0f, 0.0f, 0.0f);
    float playerYaw = 0.0f;                 // Batman faces local +Z initially.
    float cameraYaw = 0.0f;                 // Camera starts behind him.
    float cameraPitchDegrees = 14.0f;
    constexpr float kMoveSpeed = 2.4f;      // World units per second.
    constexpr float kTurnSpeed = 540.0f;    // Degrees per second.
    const float kWorldLimit = scene1.worldLimit;     // BOUNDARY EL ARD constexpr yaany value must be known while compiling
    constexpr float kPi = 3.14159265358979323846f;

    float previousFrame = static_cast<float>(glfwGetTime());
    float movementLogTimer = 0.0f;
    const float fieldOfView = glm::radians(45.0f);

    std::cout << "\nPLAYER MOVEMENT READY"
              << "\n  W / S: move forward / backward"
              << "\n  A / D: move left / right"
              << "\n  Arrow Left / Right: rotate camera around Batman"
              << "\n  Arrow Up / Down: adjust camera elevation"
              << "\n  Scroll: zoom | ESC: quit"
              << "\n  Movement speed: " << kMoveSpeed << " units/second"
              << "\n  Temporary test bounds: X/Z = +/-" << kWorldLimit
              << std::endl;

    while (!glfwWindowShouldClose(window))
    {
        const float currentFrame = static_cast<float>(glfwGetTime());
        // Clamp unusually long frames to avoid a large movement jump after a pause.
        const float deltaTime = std::clamp(currentFrame - previousFrame, 0.0f, 0.05f);
        previousFrame = currentFrame;

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        // Arrow keys rotate the view independently of Batman's body direction.
        const float cameraTurnRate = glm::radians(100.0f) * deltaTime;
        const float cameraPitchRate = 75.0f * deltaTime;
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
            cameraYaw -= cameraTurnRate;
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
            cameraYaw += cameraTurnRate;
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
            cameraPitchDegrees -= cameraPitchRate;
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
            cameraPitchDegrees += cameraPitchRate;
        cameraPitchDegrees = std::clamp(cameraPitchDegrees, -12.0f, 58.0f);

        // Calculate movement relative to the camera's horizontal direction.
        const float cameraCos = std::cos(cameraYaw);
        const float cameraSin = std::sin(cameraYaw);
        const glm::vec3 cameraForward(cameraSin, 0.0f, cameraCos);
        const glm::vec3 cameraRight(cameraCos, 0.0f, -cameraSin);

        float forwardInput = 0.0f;
        float strafeInput = 0.0f;
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) forwardInput += 1.0f;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) forwardInput -= 1.0f;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) strafeInput += 1.0f;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) strafeInput -= 1.0f;

        glm::vec3 moveDirection = cameraForward * forwardInput + cameraRight * strafeInput;
        const float inputLength = glm::length(moveDirection);
        const bool movementInput = inputLength > 0.0001f;
        bool isActuallyMoving = false;
        if (movementInput)
        {
            // Normalize so diagonal movement is not faster than straight movement.
            moveDirection /= inputLength;

            const glm::vec3 oldPosition = playerPosition;
            const glm::vec3 proposedPosition =
                oldPosition + moveDirection * kMoveSpeed * deltaTime;
            playerPosition.x = std::clamp(proposedPosition.x, -kWorldLimit, kWorldLimit);
            playerPosition.z = std::clamp(proposedPosition.z, -kWorldLimit, kWorldLimit);

            // Use the displacement after clamping, so sliding along a boundary
            // still counts as movement while pushing directly into a wall does not.
            const glm::vec3 actualDisplacement = playerPosition - oldPosition;
            const float actualDistance = glm::length(actualDisplacement);
            isActuallyMoving = actualDistance > 0.00001f;

            if (isActuallyMoving)
            {
                const glm::vec3 actualDirection = actualDisplacement / actualDistance;
                // Turn Batman toward his actual direction of travel. This lets
                // the forward walk cycle work for W/S/A/D without sideways foot sliding.
                const float targetYaw = std::atan2(actualDirection.x, actualDirection.z);
                const float yawDifference = std::remainder(targetYaw - playerYaw, 2.0f * kPi);
                const float maxYawStep = glm::radians(kTurnSpeed) * deltaTime;
                playerYaw += std::clamp(yawDifference, -maxYawStep, maxYawStep);
            }
        }

        // Only play the walk cycle when Batman is physically moving. Releasing
        // all movement keys (or pushing against a boundary) blends back to Idle.
                animator.Update(deltaTime, isActuallyMoving);

        if (joker.IsValid())
        {
            // Advance Joker's animation and upload this frame's bone matrices.
            joker.Update(deltaTime);

            const auto& jokerMatrices = joker.GetBoneMatrices();
            glBindBuffer(GL_TEXTURE_BUFFER, jokerBoneBuffer);
            glBufferSubData(
                GL_TEXTURE_BUFFER,
                0,
                static_cast<GLsizeiptr>(
                    jokerMatrices.size() * sizeof(glm::mat4)
                ),
                jokerMatrices.data()
            );
            glBindBuffer(GL_TEXTURE_BUFFER, 0);
        }
        

        // The current character test has no imported environment yet, and the
        // third-person camera follows Batman. Log world position occasionally
        // so movement can still be verified before the scene is added.
        if (isActuallyMoving)
        {
            movementLogTimer += deltaTime;
            if (movementLogTimer >= 0.5f)
            {
                std::cout << "Player position: ("
                          << playerPosition.x << ", " << playerPosition.y
                          << ", " << playerPosition.z << ")\n";
                movementLogTimer = 0.0f;
            }
        }
        else
        {
            movementLogTimer = 0.0f;
        }

        const auto& currentMatrices = animator.GetFinalBoneMatrices();
        glBindBuffer(GL_TEXTURE_BUFFER, boneBuffer);
        glBufferSubData(
            GL_TEXTURE_BUFFER,
            0,
            static_cast<GLsizeiptr>(currentMatrices.size() * sizeof(glm::mat4)),
            currentMatrices.data()
        );
        glBindBuffer(GL_TEXTURE_BUFFER, 0);

        glClearColor(0.035f, 0.045f, 0.065f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
        const float aspect = framebufferHeight > 0
            ? static_cast<float>(framebufferWidth) / static_cast<float>(framebufferHeight)
            : 1.0f;

        // Third-person camera follows behind Batman and looks toward his upper body.
        const glm::vec3 cameraTarget = playerPosition + glm::vec3(0.0f, 0.92f, 0.0f);
        const float pitchRadians = glm::radians(cameraPitchDegrees);
        const glm::vec3 cameraPosition = cameraTarget - cameraForward *
            (gCameraDistance * std::cos(pitchRadians)) +
            glm::vec3(0.0f, gCameraDistance * std::sin(pitchRadians), 0.0f);
        const glm::mat4 view = glm::lookAt(
            cameraPosition, cameraTarget, glm::vec3(0.0f, 1.0f, 0.0f)
        );
        const glm::mat4 projection = glm::perspective(
            fieldOfView, aspect, 0.05f, 100.0f
        );

        const glm::mat4 playerWorldTransform =
            glm::translate(glm::mat4(1.0f), playerPosition) *
            glm::rotate(glm::mat4(1.0f), playerYaw, glm::vec3(0.0f, 1.0f, 0.0f));
        const glm::mat4 finalCharacterTransform = playerWorldTransform * characterTransform;

        shader.use();
        shader.setMat4("model", finalCharacterTransform);
        shader.setMat4("view", view);
        shader.setMat4("projection", projection);
        shader.setVec3("cameraPosition", cameraPosition);
        scene1.Draw(shader);
        shader.setMat4("model", finalCharacterTransform); //reset for batman
        shader.setInt("boneMatrices", 2);
        shader.setBool("useSkinning", true);

        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_BUFFER, boneTexture);
        glActiveTexture(GL_TEXTURE0);

                // Draw Batman using Batman's bone matrices.
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_BUFFER, boneTexture);
        glActiveTexture(GL_TEXTURE0);

        shader.setMat4("model", finalCharacterTransform);
        batman.Draw(shader);


        // Draw Joker using Joker's independent bone matrices.
        if (joker.IsValid())
        {
            glm::mat4 jokerTransform(1.0f);

            // Temporary position: 3 units in front of Batman.
            jokerTransform = glm::translate(
                jokerTransform,
                playerPosition + glm::vec3(0.0f, 0.0f, 3.0f)
            );

            // Face Joker toward Batman.
            jokerTransform = glm::rotate(
                jokerTransform,
                glm::radians(180.0f),
                glm::vec3(0.0f, 1.0f, 0.0f)
            );

            jokerTransform = jokerTransform * jokerCharacterTransform;

            glActiveTexture(GL_TEXTURE2);
            glBindTexture(GL_TEXTURE_BUFFER, jokerBoneTexture);
            glActiveTexture(GL_TEXTURE0);

            shader.setMat4("model", jokerTransform);

            shader.setBool("useSkinning", true);
            joker.GetModel().Draw(shader);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteTextures(1, &boneTexture);
    glDeleteBuffers(1, &boneBuffer);
    glDeleteTextures(1, &jokerBoneTexture);
    glDeleteBuffers(1, &jokerBoneBuffer);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
