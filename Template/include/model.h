#ifndef MODEL_H
#define MODEL_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_inverse.hpp>

#include <assimp/Importer.hpp>
#include <assimp/config.h>
#include <assimp/material.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

// stb_image implementation is defined in this header because the project
// currently has a single C++ translation unit (main.cpp).
#include "stb_image.h"

#include "mesh.h"
#include "shader.h"
 //defin structs that our model uses
struct BoneInfo //struct that will store our bones info
{
    glm::mat4 offset{1.0f}; //hena est3mlna matrices ashan n3raf aslan napply transforming el matrices of el bone
    // ahsan 1. ashan yoba identity matrix ydrab el arkam feha mara wahda w badal ma yoba uninitialed ehstatattatata
};

struct SkeletonNode
{
    std::string name;
    glm::mat4 localTransform{1.0f};// howa hena kan lazem matrix asl our approach is to have the bones yetharako in relative to its 
    //parent fel hierarchy mashy 
    std::vector<SkeletonNode> children;
};

class Model
{
public:
    std::vector<Mesh> meshes;
    std::unordered_map<std::string, int> boneMapping;
    std::vector<BoneInfo> boneInfo;
    SkeletonNode skeletonRoot;
    glm::mat4 globalInverseTransform{1.0f};
    glm::vec3 boundsMin{0.0f};
    glm::vec3 boundsMax{0.0f};
    std::string directory;
    bool hasBounds = false;

    explicit Model(const std::string& path)
    {
        loadModel(path);
    }

    void Draw(Shader& shader)
    {
        for (Mesh& mesh : meshes)
            mesh.Draw(shader);
    }

private:
    std::unordered_map<std::string, unsigned int> textureCache;

    static std::string ToLower(std::string value)
    {
        std::transform(
            value.begin(), value.end(), value.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); }
        );
        return value;
    }

    static glm::mat4 ToGlm(const aiMatrix4x4& m)
    {
        glm::mat4 result(1.0f);
        result[0][0] = m.a1; result[1][0] = m.a2; result[2][0] = m.a3; result[3][0] = m.a4;
        result[0][1] = m.b1; result[1][1] = m.b2; result[2][1] = m.b3; result[3][1] = m.b4;
        result[0][2] = m.c1; result[1][2] = m.c2; result[2][2] = m.c3; result[3][2] = m.c4;
        result[0][3] = m.d1; result[1][3] = m.d2; result[2][3] = m.d3; result[3][3] = m.d4;
        return result;
    }

    static SkeletonNode CopyHierarchy(const aiNode* source)
    {
        SkeletonNode result;
        if (!source)
            return result;

        result.name = source->mName.C_Str();
        result.localTransform = ToGlm(source->mTransformation);
        result.children.reserve(source->mNumChildren);
        for (unsigned int i = 0; i < source->mNumChildren; ++i)
            result.children.push_back(CopyHierarchy(source->mChildren[i]));
        return result;
    }

    void UpdateBounds(const glm::vec3& p)
    {
        if (!hasBounds)
        {
            boundsMin = p;
            boundsMax = p;
            hasBounds = true;
            return;
        }
        boundsMin = glm::min(boundsMin, p);
        boundsMax = glm::max(boundsMax, p);
    }

    static void AddBoneWeight(Vertex& vertex, int boneID, float weight)
    {
        if (weight <= 0.0f)
            return;

        for (int slot = 0; slot < MAX_BONE_INFLUENCE; ++slot)
        {
            if (weight > vertex.Weights[slot])
            {
                for (int j = MAX_BONE_INFLUENCE - 1; j > slot; --j)
                {
                    vertex.Weights[j] = vertex.Weights[j - 1];
                    vertex.BoneIDs[j] = vertex.BoneIDs[j - 1];
                }
                vertex.Weights[slot] = weight;
                vertex.BoneIDs[slot] = boneID;
                return;
            }
        }
    }

    std::string ResolveTexturePath(const std::string& sourcePath) const
    {
        namespace fs = std::filesystem;

        // Convert Windows path separators to Unix-style separators.
        // This is necessary when importing FBX files exported on Windows.
        std::string portablePath = sourcePath;

        std::replace(
            portablePath.begin(),
            portablePath.end(),
            '\\',
            '/'
        );

        fs::path raw(portablePath);
        fs::path modelDirectory(directory);

        std::vector<fs::path> candidates;

        // First, try the original path if it is absolute.
        if (raw.is_absolute())
            candidates.push_back(raw);

        // Try the path relative to the model's directory.
        candidates.push_back(modelDirectory / raw);

        // Try the filename directly beside the FBX.
        candidates.push_back(modelDirectory / raw.filename());

        // Try the parent directory.
        candidates.push_back(
            modelDirectory.parent_path() / raw.filename()
        );

        // Try a textures subfolder.
        candidates.push_back(
            modelDirectory.parent_path() / "textures" / raw.filename()
        );

        for (const fs::path& candidate : candidates)
        {
            std::error_code error;

            if (fs::is_regular_file(candidate, error) && !error)
            {
                return candidate.lexically_normal().string();
            }
        }

        return {};
    }

    unsigned int LoadTextureFile(const std::string& sourcePath)
    {
        namespace fs = std::filesystem;
        std::string resolved = ResolveTexturePath(sourcePath);
        if (resolved.empty())
        {
            std::cerr << "TEXTURE NOT FOUND: " << sourcePath
                      << " (searched relative to " << directory << ")" << std::endl;
            return 0;
        }

        const auto cached = textureCache.find(resolved);
        if (cached != textureCache.end())
            return cached->second;

        int width = 0;
        int height = 0;
        int components = 0;
        unsigned char* pixels = stbi_load(
            resolved.c_str(), &width, &height, &components, 0
        );

        if (!pixels)
        {
            std::cerr << "IMAGE LOAD FAILED: " << resolved
                      << " | " << stbi_failure_reason() << std::endl;
            return 0;
        }

        GLenum format = GL_RGB;
        GLint internalFormat = GL_RGB8;
        if (components == 1) { format = GL_RED; internalFormat = GL_R8; }
        else if (components == 3) { format = GL_RGB; internalFormat = GL_RGB8; }
        else if (components == 4) { format = GL_RGBA; internalFormat = GL_RGBA8; }
        else
        {
            stbi_image_free(pixels);
            std::cerr << "UNSUPPORTED IMAGE COMPONENT COUNT: "
                      << components << " in " << resolved << std::endl;
            return 0;
        }

        unsigned int textureID = 0;
        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(
            GL_TEXTURE_2D, 0, internalFormat,
            width, height, 0, format, GL_UNSIGNED_BYTE, pixels
        );
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glBindTexture(GL_TEXTURE_2D, 0);
        stbi_image_free(pixels);

        textureCache[resolved] = textureID;
        std::cout << "TEXTURE LOADED: " << resolved
                  << " (" << width << "x" << height << ")" << std::endl;
        return textureID;
    }

    std::vector<Texture> LoadMaterialTextures(
        aiMaterial* material,
        aiTextureType type,
        const std::string& semantic
    )
    {
        std::vector<Texture> result;
        if (!material)
            return result;

        for (unsigned int i = 0; i < material->GetTextureCount(type); ++i)
        {
            aiString texturePath;
            if (material->GetTexture(type, i, &texturePath) != AI_SUCCESS)
                continue;

            Texture texture;
            texture.id = LoadTextureFile(texturePath.C_Str());
            texture.type = semantic;
            texture.path = texturePath.C_Str();
            if (texture.id != 0)
                result.push_back(texture);
        }
        return result;
    }

    Texture LoadFallbackTexture(const std::string& filename, const std::string& semantic)
    {
        Texture texture;
        texture.id = LoadTextureFile(filename);
        texture.type = semantic;
        texture.path = filename;
        return texture;
    }

    void loadModel(const std::string& path)
    {
        Assimp::Importer importer;

        // Match the animation importer: ask Assimp to evaluate FBX pivot,
        // pre-rotation and offset components into the node transforms where
        // possible, rather than preserving them as helper nodes. The model
        // hierarchy and animation hierarchy must use the same FBX policy.
        importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_PRESERVE_PIVOTS, false);

        const unsigned int flags =
            aiProcess_Triangulate |
            aiProcess_GenSmoothNormals |
            aiProcess_LimitBoneWeights |
            aiProcess_FlipUVs |
            aiProcess_ValidateDataStructure;

        const aiScene* scene = importer.ReadFile(path, flags);
        if (!scene || !scene->mRootNode || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE))
        {
            std::cerr << "MODEL IMPORT FAILED: " << path << "\n"
                      << importer.GetErrorString() << std::endl;
            return;
        }

        directory = std::filesystem::path(path).parent_path().string();
        skeletonRoot = CopyHierarchy(scene->mRootNode);
        globalInverseTransform = glm::inverse(ToGlm(scene->mRootNode->mTransformation));

        std::cout << "\n========== BATMAN MODEL IMPORT =========="
                  << "\nFile: " << path
                  << "\nMeshes in scene: " << scene->mNumMeshes
                  << "\nAnimations in scene: " << scene->mNumAnimations
                  << std::endl;

        ProcessNode(scene->mRootNode, scene);

        if (hasBounds)
        {
            const glm::vec3 size = boundsMax - boundsMin;
            std::cout << "Loaded draw meshes: " << meshes.size()
                      << "\nWeighted bones: " << boneInfo.size()
                      << "\nRaw vertex bounds min: " << boundsMin.x << ", "
                      << boundsMin.y << ", " << boundsMin.z
                      << "\nRaw vertex bounds max: " << boundsMax.x << ", "
                      << boundsMax.y << ", " << boundsMax.z
                      << "\nRaw dimensions: " << size.x << ", "
                      << size.y << ", " << size.z
                      << std::endl;
        }

        std::cout << "========== END MODEL IMPORT ==========\n" << std::endl;
    }

    void ProcessNode(aiNode* node, const aiScene* scene)
    {
        for (unsigned int i = 0; i < node->mNumMeshes; ++i)
        {
            const unsigned int meshIndex = node->mMeshes[i];
            if (meshIndex >= scene->mNumMeshes)
                continue;
            meshes.push_back(ProcessMesh(scene->mMeshes[meshIndex], scene));
        }

        for (unsigned int i = 0; i < node->mNumChildren; ++i)
            ProcessNode(node->mChildren[i], scene);
    }

    Mesh ProcessMesh(aiMesh* mesh, const aiScene* scene)
    {
        std::vector<Vertex> vertices(mesh->mNumVertices);
        std::vector<unsigned int> indices;
        std::vector<Texture> textures;
        glm::vec3 materialColor(0.045f, 0.05f, 0.06f);
        float emissiveStrength = 0.9f;

        for (unsigned int i = 0; i < mesh->mNumVertices; ++i)
        {
            Vertex& vertex = vertices[i];
            const aiVector3D& p = mesh->mVertices[i];
            vertex.Position = glm::vec3(p.x, p.y, p.z);
            UpdateBounds(vertex.Position);

            if (mesh->HasNormals())
            {
                const aiVector3D& n = mesh->mNormals[i];
                vertex.Normal = glm::normalize(glm::vec3(n.x, n.y, n.z));
            }
            else
                vertex.Normal = glm::vec3(0.0f, 1.0f, 0.0f);

            if (mesh->HasTextureCoords(0))
            {
                const aiVector3D& uv = mesh->mTextureCoords[0][i];
                vertex.TexCoords = glm::vec2(uv.x, uv.y);
            }
        }

        // Build a single consistent ID for each named bone across the whole FBX.
        for (unsigned int boneIndex = 0; boneIndex < mesh->mNumBones; ++boneIndex)
        {
            const aiBone* sourceBone = mesh->mBones[boneIndex];
            const std::string boneName = sourceBone->mName.C_Str();
            int boneID = -1;

            const auto found = boneMapping.find(boneName);
            if (found == boneMapping.end())
            {
                boneID = static_cast<int>(boneInfo.size());
                boneMapping[boneName] = boneID;
                BoneInfo info;
                info.offset = ToGlm(sourceBone->mOffsetMatrix);
                boneInfo.push_back(info);
            }
            else
            {
                boneID = found->second;
                // Multiple FBX meshes should use the same bind offset for a shared bone.
                const glm::mat4 candidate = ToGlm(sourceBone->mOffsetMatrix);
                float maxDifference = 0.0f;
                for (int c = 0; c < 4; ++c)
                    for (int r = 0; r < 4; ++r)
                        maxDifference = std::max(
                            maxDifference,
                            std::abs(candidate[c][r] - boneInfo[boneID].offset[c][r])
                        );
                if (maxDifference > 0.001f)
                    std::cerr << "WARNING: Different bind offsets for shared bone "
                              << boneName << "; this asset may need per-mesh bone offsets."
                              << std::endl;
            }

            for (unsigned int w = 0; w < sourceBone->mNumWeights; ++w)
            {
                const aiVertexWeight& weight = sourceBone->mWeights[w];
                if (weight.mVertexId < vertices.size())
                    AddBoneWeight(vertices[weight.mVertexId], boneID, weight.mWeight);
            }
        }

        for (Vertex& vertex : vertices)
        {
            const float total = vertex.Weights.x + vertex.Weights.y +
                                vertex.Weights.z + vertex.Weights.w;
            if (total > 0.0f)
                vertex.Weights /= total;
        }

        for (unsigned int i = 0; i < mesh->mNumFaces; ++i)
        {
            const aiFace& face = mesh->mFaces[i];
            for (unsigned int j = 0; j < face.mNumIndices; ++j)
                indices.push_back(face.mIndices[j]);
        }

        if (mesh->mMaterialIndex < scene->mNumMaterials)
        {
            aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];
            aiString materialNameValue;
            material->Get(AI_MATKEY_NAME, materialNameValue);
            const std::string materialName = materialNameValue.C_Str();
            const std::string lowerName = ToLower(materialName);

            aiColor3D diffuseColor(0.08f, 0.09f, 0.11f);
            if (material->Get(AI_MATKEY_COLOR_DIFFUSE, diffuseColor) == AI_SUCCESS)
                materialColor = glm::vec3(diffuseColor.r, diffuseColor.g, diffuseColor.b);

            std::vector<Texture> diffuse = LoadMaterialTextures(
                material, aiTextureType_BASE_COLOR, "texture_diffuse"
            );
            if (diffuse.empty())
                diffuse = LoadMaterialTextures(
                    material, aiTextureType_DIFFUSE, "texture_diffuse"
                );

            std::vector<Texture> emissive = LoadMaterialTextures(
                material, aiTextureType_EMISSIVE, "texture_emissive"
            );

            // The package supplied with this character contains only the leg
            // diffuse and emissive images. Reuse them for the body/cap materials
            // when the FBX's external image reference cannot be resolved.
            const bool isBatmanModel =
            directory.find("batman_legendary") != std::string::npos;

            const bool isLegBodyOrCap =
            isBatmanModel &&
            (lowerName.find("body") != std::string::npos ||
            lowerName.find("cap") != std::string::npos);
                

            if (diffuse.empty() && isLegBodyOrCap)
                diffuse.push_back(LoadFallbackTexture("TimFoxBatman_leg_d.png", "texture_diffuse"));

            // Do not assign TimFoxBatman_leg_e.png to body/cap materials.
            // It is a leg emissive atlas (bright yellow markings), not a cape
            // or torso map. Only use emissive textures explicitly referenced
            // by the FBX material; otherwise leave this material non-emissive.

            diffuse.erase(
                std::remove_if(diffuse.begin(), diffuse.end(),
                    [](const Texture& t) { return t.id == 0; }),
                diffuse.end()
            );
            emissive.erase(
                std::remove_if(emissive.begin(), emissive.end(),
                    [](const Texture& t) { return t.id == 0; }),
                emissive.end()
            );

            if (!diffuse.empty())
                materialColor = glm::vec3(1.0f);
            else if (lowerName.find("gun") != std::string::npos)
                materialColor = glm::vec3(0.035f, 0.04f, 0.05f);
            else if (materialColor.r > 0.65f && materialColor.g > 0.65f && materialColor.b > 0.65f)
                materialColor = glm::vec3(0.045f, 0.05f, 0.06f);

            textures.insert(textures.end(), diffuse.begin(), diffuse.end());
            textures.insert(textures.end(), emissive.begin(), emissive.end());

            std::cout << "Material: " << materialName
                      << " | diffuse maps: " << diffuse.size()
                      << " | emissive maps: " << emissive.size()
                      << " | vertices: " << mesh->mNumVertices
                      << " | weighted bones: " << mesh->mNumBones
                      << std::endl;
        }
        else
        {
            std::cout << "Mesh without material: " << mesh->mName.C_Str() << std::endl;
        }

        return Mesh(
            std::move(vertices),
            std::move(indices),
            std::move(textures),
            materialColor,
            emissiveStrength
        );
    }
};

#endif // MODEL_H
