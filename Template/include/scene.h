#ifndef SCENE_H
#define SCENE_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "shader.h"
#include "model.h"

// SCENE 1: outside the asylum at night (ground, fence, building, props)
class Scene1
{
public:


    // so batman doesnt walk off edge
    float worldLimit = 19.0f;

    // loading everything in scene1 (outside)
    Scene1()
        : ground(RESOURCES_DIR "models/outsideground/plane.fbx")
    {
        // scale 400 to be 40 units
        groundTransform = glm::scale(glm::mat4(1.0f), glm::vec3(0.1f));
    }

    // draw every model of this scene
    void Draw(Shader& shader)
    {
        shader.setBool("useSkinning", false);   // no bending
        shader.setFloat("uvScale", 10.0f);      // repeat the ground tiles
        shader.setMat4("model", groundTransform);
        ground.Draw(shader);

        shader.setFloat("uvScale", 1.0f);       // back to normal for the next model
    }

private:
    Model ground;
    glm::mat4 groundTransform;
};

#endif