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

// moonlight 
uniform vec3 moonDirection;
uniform vec3 moonColor;
uniform vec3 moonAmbient;

// spotlight
uniform vec3 spotPosition;
uniform vec3 spotDirection;
uniform vec3 spotColor;
uniform float spotInner;
uniform float spotOuter;
uniform float lightIntensity;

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
    vec3 L = normalize(-moonDirection);
    vec3 V = normalize(cameraPosition - WorldPosition);
    vec3 H = normalize(L + V);

    float diffuseAmount = max(dot(N, L), 0.0);
    float specularAmount = pow(max(dot(N, H), 0.0), 40.0) * 0.03;

    // moonlight
    vec3 lighting = albedo * (moonAmbient + moonColor * diffuseAmount);
    vec3 specular = moonColor * specularAmount;

    vec3 emission = vec3(0.0);
    if (hasEmissiveTexture)
        emission = texture(texture_emissive1, TexCoords).rgb * emissiveStrength;

    for (int i = 0; i < numPointLights; i++)
    lighting += CalcPointLight(pointLights[i], N, WorldPosition, V, albedo);
     // ana henaaaa: the spotlight cone
    vec3 toSpot = spotPosition - WorldPosition;
    float spotDistance = max(length(toSpot), 0.001);
    vec3 spotL = toSpot / spotDistance;

    float cone = dot(-spotL, normalize(spotDirection));
    float edge = smoothstep(spotOuter, spotInner, cone);

    float attenuation = 1.0 /
        (1.0 + 0.12 * spotDistance + 0.08 * spotDistance * spotDistance);

    float spotDiffuse = max(dot(N, spotL), 0.0);
    lighting += albedo * spotColor * spotDiffuse * edge * attenuation;
    FragColor = vec4((lighting + specular + emission) * lightIntensity, 1.0);
}
