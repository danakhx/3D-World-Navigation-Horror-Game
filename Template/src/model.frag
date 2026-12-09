#version 410 core

in vec2 TexCoords;
in vec3 WorldPosition;
in vec3 WorldNormal;

out vec4 FragColor;

uniform sampler2D texture_diffuse1;
uniform sampler2D texture_emissive1;
uniform bool hasDiffuseTexture;
uniform bool hasEmissiveTexture;
uniform vec3 materialColor;
uniform float emissiveStrength;
uniform vec3 cameraPosition;

// Indoor orthographic cutaway. The plane is enabled only while room meshes
// are drawn; it is disabled for Batman, Joker, doors and outdoor geometry.
uniform bool useClipPlane;
uniform vec3 clipPlaneNormal;
uniform float clipPlaneOffset;

void main()
{
    if (useClipPlane)
    {
        float signedDistance = dot(WorldPosition, clipPlaneNormal) + clipPlaneOffset;
        if (signedDistance < 0.0)
            discard;
    }

    vec3 albedo = materialColor;
    if (hasDiffuseTexture)
        albedo *= texture(texture_diffuse1, TexCoords).rgb;

    vec3 N = normalize(WorldNormal);
    vec3 L = normalize(vec3(-0.35, 0.85, 0.45));
    vec3 V = normalize(cameraPosition - WorldPosition);
    vec3 H = normalize(L + V);

    float diffuseAmount = max(dot(N, L), 0.0);
    float specularAmount = pow(max(dot(N, H), 0.0), 40.0) * 0.18;

    vec3 lighting = albedo * (0.30 + 0.70 * diffuseAmount);
    vec3 specular = vec3(specularAmount);

    vec3 emission = vec3(0.0);
    if (hasEmissiveTexture)
        emission = texture(texture_emissive1, TexCoords).rgb * emissiveStrength;

    FragColor = vec4(lighting + specular + emission, 1.0);
}
