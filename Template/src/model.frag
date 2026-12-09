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

struct PointLight {
    vec3 position;

    float constant;
    float linear;
    float quadratic;

    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};
#define NR_POINT_LIGHTS 8
uniform PointLight pointLights[NR_POINT_LIGHTS];
uniform int numPointLights;

// Flashlight beam (one spotlight), set by RoomProps::ApplyLight in scene 2
uniform bool spotLightOn;
uniform vec3 spotPosition;
uniform vec3 spotDirection;
uniform vec3 spotColor;
uniform float spotCutOff;        // cos of the inner angle
uniform float spotOuterCutOff;   // cos of the outer angle
uniform float spotConstant;
uniform float spotLinear;
uniform float spotQuadratic;

uniform bool useClipPlane;
uniform vec3 clipPlaneNormal;
uniform float clipPlaneOffset;

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 albedo)
{
    vec3 lightDir = normalize(light.position - fragPos);
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    // specular shading (Blinn-Phong)
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), 40.0);
    // attenuation
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance +
                               light.quadratic * (distance * distance));
    vec3 ambient  = light.ambient  * albedo;
    vec3 diffuse  = light.diffuse  * diff * albedo;
    vec3 specular = light.specular * spec * 0.18;
    return (ambient + diffuse + specular) * attenuation;
}

vec3 CalcSpotLight(vec3 normal, vec3 fragPos, vec3 viewDir, vec3 albedo)
{
    vec3 lightDir = normalize(spotPosition - fragPos);
    // how far inside the cone this point is: 1 inside the inner angle, 0 outside the outer angle
    float theta = dot(lightDir, normalize(-spotDirection));
    float intensity = clamp((theta - spotOuterCutOff) / (spotCutOff - spotOuterCutOff), 0.0, 1.0);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), 40.0);
    float distance = length(spotPosition - fragPos);
    float attenuation = 1.0 / (spotConstant + spotLinear * distance + spotQuadratic * (distance * distance));
    vec3 diffuse = spotColor * diff * albedo;
    vec3 specular = spotColor * spec * 0.18;
    return (diffuse + specular) * intensity * attenuation;
}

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
    float specularAmount = pow(max(dot(N, H), 0.0), 40.0) * 0.03;

    // Dark ambient keeps the suit charcoal instead of washing it out.
    vec3 lighting = albedo * (0.15 + 0.35 * diffuseAmount);
    vec3 specular = vec3(specularAmount);

    vec3 emission = vec3(0.0);
    if (hasEmissiveTexture)
        emission = texture(texture_emissive1, TexCoords).rgb * emissiveStrength;

    for (int i = 0; i < numPointLights; i++)
    lighting += CalcPointLight(pointLights[i], N, WorldPosition, V, albedo);
    if (spotLightOn)
        lighting += CalcSpotLight(N, WorldPosition, V, albedo);
    FragColor = vec4(lighting + specular + emission, 1.0);
}
