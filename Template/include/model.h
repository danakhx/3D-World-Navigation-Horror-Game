#ifndef MODEL_H
#define MODEL_H

#include <algorithm>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <cfloat>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

// stb_image implementation must be defined in exactly one translation unit.
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "mesh.h"
#include "shader.h"

#include <string>
#include <vector>
#include <iostream>
#include <cstring>

unsigned int TextureFromFile(const char* path, const std::string& directory);

class Model {
public:
    std::vector<Texture> textures_loaded;
    std::vector<Mesh> meshes;
    std::string directory;

    Model(const std::string& path) {
        loadModel(path);
    }

    void Draw(Shader& shader) {
        for (Mesh& mesh : meshes) {
            mesh.Draw(shader);
        }
    }

private:
    void loadModel(const std::string& path) {
        Assimp::Importer importer;

        const aiScene* scene = importer.ReadFile(
            path,
            aiProcess_Triangulate |
            aiProcess_FlipUVs |
            aiProcess_GenNormals
        );

        if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode) {
            std::cerr << "ERROR::ASSIMP:: " << importer.GetErrorString() << std::endl;
            return;
        }

        const std::size_t slash = path.find_last_of("/\\");
        directory = (slash == std::string::npos) ? "." : path.substr(0, slash);

        std::cout << "ASSIMP LOADED SUCCESSFULLY!" << std::endl;
        std::cout << "Number of meshes: " << scene->mNumMeshes << std::endl;

        // Process every mesh, including the head and both eye meshes.
        processNode(scene->mRootNode, scene);

        // Diagnostic model bounds (in the imported mesh coordinate system).
        glm::vec3 minBounds(FLT_MAX);
        glm::vec3 maxBounds(-FLT_MAX);

        for (unsigned int i = 0; i < scene->mNumMeshes; ++i) {
            const aiMesh* mesh = scene->mMeshes[i];
            for (unsigned int j = 0; j < mesh->mNumVertices; ++j) {
                const glm::vec3 p(
                    mesh->mVertices[j].x,
                    mesh->mVertices[j].y,
                    mesh->mVertices[j].z
                );
                minBounds = glm::min(minBounds, p);
                maxBounds = glm::max(maxBounds, p);
            }
        }

        std::cout << "Meshes processed: " << meshes.size() << std::endl;
        std::cout << "Model minimum: " << minBounds.x << ", "
                  << minBounds.y << ", " << minBounds.z << std::endl;
        std::cout << "Model maximum: " << maxBounds.x << ", "
                  << maxBounds.y << ", " << maxBounds.z << std::endl;
    }

     
    void processNode(aiNode* node, const aiScene* scene)
    {
        for (unsigned int i = 0; i < node->mNumMeshes; i++)
        {
            aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];

            bool skipMesh = false;

            if (mesh->mMaterialIndex < scene->mNumMaterials)
            {
                aiString materialName;

                scene->mMaterials[mesh->mMaterialIndex]->Get(
                    AI_MATKEY_NAME, materialName
                );

                std::string name = materialName.C_Str();

                std::transform(
                    name.begin(), name.end(), name.begin(),
                    [](unsigned char c) {
                        return static_cast<char>(std::tolower(c));
                    }
                );

                // Hide Wetline because it creates the coloured eye bands.
                if (name.find("wetline") != std::string::npos)
                {
                    skipMesh = true;
                    std::cout << "HIDING WETLINE: "
                            << materialName.C_Str() << std::endl;
                }

                // Hide the untextured lens, which may cover the eyeball.
                else if (name.find("eyeball_lens") != std::string::npos)
                {
                    skipMesh = true;
                    std::cout << "HIDING EYE LENS: "
                            << materialName.C_Str() << std::endl;
                }
            }

            // Keep the actual eyeball mesh!
            if (!skipMesh)
            {
                meshes.push_back(processMesh(mesh, scene));
            }
        }

        for (unsigned int i = 0; i < node->mNumChildren; i++)
        {
            processNode(node->mChildren[i], scene);
        }
    }


    Mesh processMesh(aiMesh* mesh, const aiScene* scene) {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;
        std::vector<Texture> textures;

        // 1. Load vertex data.
        for (unsigned int i = 0; i < mesh->mNumVertices; ++i) {
            Vertex vertex;

            vertex.Position = glm::vec3(
                mesh->mVertices[i].x,
                mesh->mVertices[i].y,
                mesh->mVertices[i].z
            );

            if (mesh->HasNormals()) {
                vertex.Normal = glm::vec3(
                    mesh->mNormals[i].x,
                    mesh->mNormals[i].y,
                    mesh->mNormals[i].z
                );
            } else {
                vertex.Normal = glm::vec3(0.0f, 1.0f, 0.0f);
            }

            if (mesh->mTextureCoords[0]) {
                vertex.TexCoords = glm::vec2(
                    mesh->mTextureCoords[0][i].x,
                    mesh->mTextureCoords[0][i].y
                );
            } else {
                vertex.TexCoords = glm::vec2(0.0f, 0.0f);
            }

            vertices.push_back(vertex);
        }

        // 2. Load face indices.
        for (unsigned int i = 0; i < mesh->mNumFaces; ++i) {
            const aiFace& face = mesh->mFaces[i];
            for (unsigned int j = 0; j < face.mNumIndices; ++j) {
                indices.push_back(face.mIndices[j]);
            }
        }

        // 3. Load material textures.
        if (mesh->mMaterialIndex < scene->mNumMaterials) {
            aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];
            aiString aiMaterialName;
            material->Get(AI_MATKEY_NAME, aiMaterialName);
            const std::string materialName = aiMaterialName.C_Str();
            if (materialName.find("eyeball") != std::string::npos)
            {
                glm::vec3 meshMin(FLT_MAX);
                glm::vec3 meshMax(-FLT_MAX);

                for (unsigned int i = 0; i < mesh->mNumVertices; i++)
                {
                    glm::vec3 p(
                        mesh->mVertices[i].x,
                        mesh->mVertices[i].y,
                        mesh->mVertices[i].z
                    );

                    meshMin = glm::min(meshMin, p);
                    meshMax = glm::max(meshMax, p);
                }

                std::cout << "\n===== EYEBALL MESH SIZE =====" << std::endl;
                std::cout << "Mesh name: " << mesh->mName.C_Str() << std::endl;

                std::cout << "Minimum: "
                        << meshMin.x << ", "
                        << meshMin.y << ", "
                        << meshMin.z << std::endl;

                std::cout << "Maximum: "
                        << meshMax.x << ", "
                        << meshMax.y << ", "
                        << meshMax.z << std::endl;

                std::cout << "Dimensions: "
                        << meshMax.x - meshMin.x << ", "
                        << meshMax.y - meshMin.y << ", "
                        << meshMax.z - meshMin.z << std::endl;

                std::cout << "Vertices: " << mesh->mNumVertices << std::endl;
            }
            // Diagnose eyeball texture coordinates
            if (materialName.find("eyeball") != std::string::npos)
            {
                std::cout << "\n===== EYE UV DIAGNOSTIC =====" << std::endl;
                std::cout << "Material: " << materialName << std::endl;
                std::cout << "Mesh: " << mesh->mName.C_Str() << std::endl;
                std::cout << "Vertices: " << mesh->mNumVertices << std::endl;

                if (mesh->mTextureCoords[0])
                {
                    glm::vec2 uvMin(FLT_MAX);
                    glm::vec2 uvMax(-FLT_MAX);

                    for (unsigned int i = 0; i < mesh->mNumVertices; i++)
                    {
                        glm::vec2 uv(
                            mesh->mTextureCoords[0][i].x,
                            mesh->mTextureCoords[0][i].y
                        );

                        uvMin = glm::min(uvMin, uv);
                        uvMax = glm::max(uvMax, uv);
                    }

                    std::cout << "U range: " << uvMin.x << " to " << uvMax.x << std::endl;
                    std::cout << "V range: " << uvMin.y << " to " << uvMax.y << std::endl;
                }
                else
                {
                    std::cout << "NO UV COORDINATES!" << std::endl;
                }
            }

            // First try PBR base-colour, then traditional diffuse.
            std::vector<Texture> diffuseMaps = loadMaterialTextures(
                material,
                aiTextureType_BASE_COLOR,
                "texture_diffuse"
            );

            if (diffuseMaps.empty()) {
                diffuseMaps = loadMaterialTextures(
                    material,
                    aiTextureType_DIFFUSE,
                    "texture_diffuse"
                );
            }

            // Some FBX materials do not expose their diffuse map through Assimp.
            // Match only known *_D colour maps; never use *_N, *_R, *_M, or mask maps here.
            if (diffuseMaps.empty()) {
                std::string fallbackFile;
                if (materialName == "Batman_BM3_V2_eyeball_MAT_INST")
                {
                    fallbackFile = "Batman_BM3_V2_Eye_High_D2.png";
                }
                else if (materialName.find("Cape") != std::string::npos)
                {
                    fallbackFile = "Batman_BM3_V2_Cape_D.png";
                }

                if (materialName.find("Cape") != std::string::npos)
                    fallbackFile = "Batman_BM3_V2_Cape_D.png";
                else if (materialName.find("Wetline") != std::string::npos)
                    fallbackFile = "Batman_BM3_V2_Wetline_D.png";
                else if (materialName.find("Leather_1") != std::string::npos)
                    fallbackFile = "Batman_BM3_V2_Leather_1_D.png";
                else if (materialName.find("Leather_2") != std::string::npos)
                    fallbackFile = "Batman_BM3_V2_Leather_2_D.png";
                else if (materialName.find("Rubber") != std::string::npos)
                    fallbackFile = "Batman_BM3_V2_Rubber_D.png";
                else if (materialName.find("NanoSuit") != std::string::npos)
                    fallbackFile = "Batman_BM3_V2_NanoSuit_D.png";
                else if (materialName.find("Metal_1") != std::string::npos)
                    fallbackFile = "Batman_BM3_V2_Metal_1_D.png";
                else if (materialName.find("Hardleather") != std::string::npos)
                    fallbackFile = "Batman_BM3_V2_Hardleather_D.png";
                else if (materialName.find("Belt") != std::string::npos)
                    fallbackFile = "Batman_BM3_V2_Belt_D.png";
                else if (materialName.find("Gloves") != std::string::npos)
                    fallbackFile = "Batman_BM3_V2_Gloves_D.png";
                // Deliberately do not guess eye textures: the supplied eye images
                // are special eye maps and need their correct material/UV assignment.

                if (!fallbackFile.empty()) {
                    Texture texture;
                    texture.id = TextureFromFile(fallbackFile.c_str(), directory);
                    texture.type = "texture_diffuse";
                    texture.path = fallbackFile;

                    if (texture.id != 0) {
                        diffuseMaps.push_back(texture);
                        textures_loaded.push_back(texture);
                        std::cout << "MANUALLY MATCHED: " << materialName
                                  << " -> " << fallbackFile << std::endl;
                    }
                }
            }

            textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());

            // Keep conventional specular maps if the FBX provides them.
            auto specularMaps = loadMaterialTextures(
                material,
                aiTextureType_SPECULAR,
                "texture_specular"
            );
            textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());
        }

        return Mesh(vertices, indices, textures);
    }

    std::vector<Texture> loadMaterialTextures(
        aiMaterial* material,
        aiTextureType type,
        const std::string& typeName
    ) {
        std::vector<Texture> textures;

        for (unsigned int i = 0; i < material->GetTextureCount(type); ++i) {
            aiString texturePath;
            if (material->GetTexture(type, i, &texturePath) != AI_SUCCESS) {
                continue;
            }

            // Cache key is the normalized source path.
            std::string cacheKey = texturePath.C_Str();
            std::replace(cacheKey.begin(), cacheKey.end(), '\\', '/');

            bool alreadyLoaded = false;
            for (const Texture& loaded : textures_loaded) {
                std::string loadedPath = loaded.path;
                std::replace(loadedPath.begin(), loadedPath.end(), '\\', '/');
                if (loadedPath == cacheKey) {
                    textures.push_back(loaded);
                    alreadyLoaded = true;
                    break;
                }
            }

            if (!alreadyLoaded) {
                Texture texture;
                texture.id = TextureFromFile(texturePath.C_Str(), directory);
                texture.type = typeName;
                texture.path = cacheKey;

                if (texture.id != 0) {
                    textures.push_back(texture);
                    textures_loaded.push_back(texture);
                }
            }
        }

        return textures;
    }
};

// Load an image and upload it to an OpenGL texture.
inline unsigned int TextureFromFile(const char* path, const std::string& directory) {
    std::string normalizedPath(path ? path : "");
    std::replace(normalizedPath.begin(), normalizedPath.end(), '\\', '/');

    const std::size_t slash = normalizedPath.find_last_of('/');
    const std::string filenameOnly = (slash == std::string::npos)
        ? normalizedPath
        : normalizedPath.substr(slash + 1);

    // Batman FBX is in models/batman/source; textures are in models/batman/textures.
    const std::string filename = directory + "/../textures/" + filenameOnly;

    int width = 0;
    int height = 0;
    int nrComponents = 0;
    unsigned char* data = stbi_load(
        filename.c_str(),
        &width,
        &height,
        &nrComponents,
        0
    );

    if (!data) {
        std::cerr << "TEXTURE FAILED: " << filename << std::endl;
        return 0;
    }

    GLenum format = GL_RGB;
    GLenum internalFormat = GL_RGB;

    if (nrComponents == 1) {
        format = GL_RED;
        internalFormat = GL_RED;
    } else if (nrComponents == 3) {
        format = GL_RGB;
        internalFormat = GL_RGB;
    } else if (nrComponents == 4) {
        format = GL_RGBA;
        internalFormat = GL_RGBA;
    } else {
        stbi_image_free(data);
        std::cerr << "UNSUPPORTED TEXTURE FORMAT: " << filename << std::endl;
        return 0;
    }

    unsigned int textureID = 0;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        internalFormat,
        width,
        height,
        0,
        format,
        GL_UNSIGNED_BYTE,
        data
    );
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(data);

    std::cout << "TEXTURE LOADED: " << filename
              << " (" << width << "x" << height << ")" << std::endl;

    return textureID;
}

#endif // MODEL_H
