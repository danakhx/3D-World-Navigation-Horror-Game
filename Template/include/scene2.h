//HERE WILL BE SCENE 2 EL HWA GOWA EL ASYLUM
//THEN IF CONDITION FL RENDER LOOP YA EL SCENE DA YA EL TANY

#ifndef SCENE2_H
#define SCENE2_H

#include <algorithm>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "shader.h"
#include "model.h"

class Scene2
{
private:
    Model room;

public:
    float minX = -4.4f, maxX = 1.8f;
    float minZ = -5.0f, maxZ = 4.85f;
    float ceilingY = 2.76f;
    glm::vec3 spawnPosition = glm::vec3(-1.3f, 0.0f, -4.3f);

    Scene2()
        : room(RESOURCES_DIR "models/main_room/room.obj")
    {
    }

    glm::vec3 ClampMove(glm::vec3 proposed) const
    {
        proposed.x = std::clamp(proposed.x, minX, maxX);
        proposed.z = std::clamp(proposed.z, minZ, maxZ);
        proposed.y = 0.0f;
        return proposed;
    }
    glm::vec3 ClampCamera(glm::vec3 cameraPosition) const
    {
        cameraPosition.x = std::clamp(cameraPosition.x, minX - 0.2f, maxX + 0.2f);
        cameraPosition.z = std::clamp(cameraPosition.z, minZ - 0.2f, maxZ + 0.2f);
        cameraPosition.y = std::min(cameraPosition.y, ceilingY - 0.2f);
        return cameraPosition;
    }
     void Draw(Shader& shader)
    {
        shader.setBool("useSkinning", false);
        shader.setFloat("uvScale", 1.0f);
        shader.setMat4("model", glm::mat4(1.0f));
        room.Draw(shader);
    }
};

#endif