#version 410 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;
layout (location = 3) in ivec4 aBoneIDs;
layout (location = 4) in vec4 aWeights;

out vec2 TexCoords;
out vec3 WorldPosition;
out vec3 WorldNormal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform samplerBuffer boneMatrices;
uniform bool useSkinning;
uniform float uvScale;

mat4 getBoneMatrix(int boneID)
{
    int baseIndex = boneID * 4;
    return mat4(
        texelFetch(boneMatrices, baseIndex),
        texelFetch(boneMatrices, baseIndex + 1),
        texelFetch(boneMatrices, baseIndex + 2),
        texelFetch(boneMatrices, baseIndex + 3)
    );
}

void main()
{
    TexCoords = aTexCoords * uvScale;

    vec4 localPosition = vec4(aPos, 1.0);
    vec3 localNormal = aNormal;
    float totalWeight = dot(aWeights, vec4(1.0));

    if (useSkinning && totalWeight > 0.0001)
    {
        mat4 skinMatrix = mat4(0.0);

        if (aWeights.x > 0.0) skinMatrix += getBoneMatrix(aBoneIDs.x) * aWeights.x;
        if (aWeights.y > 0.0) skinMatrix += getBoneMatrix(aBoneIDs.y) * aWeights.y;
        if (aWeights.z > 0.0) skinMatrix += getBoneMatrix(aBoneIDs.z) * aWeights.z;
        if (aWeights.w > 0.0) skinMatrix += getBoneMatrix(aBoneIDs.w) * aWeights.w;

        skinMatrix /= totalWeight;
        localPosition = skinMatrix * localPosition;
        localNormal = mat3(skinMatrix) * localNormal;
    }

    vec4 worldPosition = model * localPosition;
    WorldPosition = worldPosition.xyz;
    WorldNormal = mat3(transpose(inverse(model))) * localNormal;

    gl_Position = projection * view * worldPosition;
}
