#ifndef SCENE_H
#define SCENE_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "shader.h"
#include "model.h"

// SCENE 1 aka outside the asylum at night (ground, fence, building, plants, etc)
class Scene1
{
private:
    Model ground;
    glm::mat4 groundTransform;
    Model building;
    glm::mat4 buildingTransform;

public:


    // so batman doesnt walk off edge
    float minX= -29.0f; //ground is from -30 to 30
    float maxX= 29.0f;
    float minZ= -29.0f;
    float maxZ= 10.8f; //steps of hospital aka building z pos - scale * 0.876-0.4

    // loading everything in scene1 (outside)
    Scene1()
        : ground(RESOURCES_DIR "models/outsideground/plane.fbx"),
        building(RESOURCES_DIR "models/building/building.obj")
    {
        // scale 400 to be 60 units
        groundTransform = glm::scale(glm::mat4(1.0f), glm::vec3(0.15f));
        buildingTransform= glm::mat4(1.0f); //set identity matrix
        buildingTransform= glm::translate(buildingTransform, glm::vec3(0.0f,9.42f,20.0f));
        buildingTransform=glm::rotate(buildingTransform, glm::radians(180.0f), glm::vec3(0.0f,1.0f,0.0f));
        buildingTransform=glm::scale(buildingTransform, glm::vec3(10.0f));
    }

    // draw every model of this scene
    void Draw(Shader& shader)
    {
        shader.setBool("useSkinning", false);   // no bending
        shader.setFloat("uvScale", 10.0f);      // repeat the ground tiles
        shader.setMat4("model", groundTransform);
        ground.Draw(shader);

        shader.setFloat("uvScale", 1.0f);       // back to normal for the next model
        shader.setMat4("model", buildingTransform);
        building.Draw(shader);
    }


};

#endif