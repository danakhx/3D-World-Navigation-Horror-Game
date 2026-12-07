#ifndef MESH_H
#define MESH_H

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "shader.h"

constexpr int MAX_BONE_INFLUENCE = 4;

struct Vertex
{
    glm::vec3 Position{0.0f};
    glm::vec3 Normal{0.0f, 1.0f, 0.0f};
    glm::vec2 TexCoords{0.0f};
    glm::ivec4 BoneIDs{0};
    glm::vec4 Weights{0.0f};
};

struct Texture
{
    unsigned int id = 0;
    std::string type;
    std::string path;
};

class Mesh
{
public:
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture> textures;
    unsigned int VAO = 0;
    glm::vec3 materialColor{0.045f, 0.05f, 0.06f};
    float emissiveStrength = 0.85f;

    Mesh(
        std::vector<Vertex> inputVertices,
        std::vector<unsigned int> inputIndices,
        std::vector<Texture> inputTextures,
        const glm::vec3& inputMaterialColor,
        float inputEmissiveStrength
    )
        : vertices(std::move(inputVertices)),
          indices(std::move(inputIndices)),
          textures(std::move(inputTextures)),
          materialColor(inputMaterialColor),
          emissiveStrength(inputEmissiveStrength)
    {
        setupMesh();
    }

    void Draw(Shader& shader)
    {
        bool hasDiffuse = false;
        bool hasEmissive = false;

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, 0);

        for (const Texture& texture : textures)
        {
            if (texture.id == 0)
                continue;

            if (texture.type == "texture_diffuse" && !hasDiffuse)
            {
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, texture.id);
                hasDiffuse = true;
            }
            else if (texture.type == "texture_emissive" && !hasEmissive)
            {
                glActiveTexture(GL_TEXTURE1);
                glBindTexture(GL_TEXTURE_2D, texture.id);
                hasEmissive = true;
            }
        }

        shader.setInt("texture_diffuse1", 0);
        shader.setInt("texture_emissive1", 1);
        shader.setBool("hasDiffuseTexture", hasDiffuse);
        shader.setBool("hasEmissiveTexture", hasEmissive);
        shader.setVec3("materialColor", materialColor);
        shader.setFloat("emissiveStrength", emissiveStrength);

        glBindVertexArray(VAO);
        glDrawElements(
            GL_TRIANGLES,
            static_cast<GLsizei>(indices.size()),
            GL_UNSIGNED_INT,
            nullptr
        );
        glBindVertexArray(0);
        glActiveTexture(GL_TEXTURE0);
    }

private:
    unsigned int VBO = 0;
    unsigned int EBO = 0;

    void setupMesh()
    {
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(
            GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
            vertices.data(),
            GL_STATIC_DRAW
        );

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(
            GL_ELEMENT_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned int)),
            indices.data(),
            GL_STATIC_DRAW
        );

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(
            0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
            reinterpret_cast<void*>(offsetof(Vertex, Position))
        );

        glEnableVertexAttribArray(1);
        glVertexAttribPointer(
            1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
            reinterpret_cast<void*>(offsetof(Vertex, Normal))
        );

        glEnableVertexAttribArray(2);
        glVertexAttribPointer(
            2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
            reinterpret_cast<void*>(offsetof(Vertex, TexCoords))
        );

        glEnableVertexAttribArray(3);
        glVertexAttribIPointer(
            3, 4, GL_INT, sizeof(Vertex),
            reinterpret_cast<void*>(offsetof(Vertex, BoneIDs))
        );

        glEnableVertexAttribArray(4);
        glVertexAttribPointer(
            4, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex),
            reinterpret_cast<void*>(offsetof(Vertex, Weights))
        );

        glBindVertexArray(0);
    }
};

#endif // MESH_H
