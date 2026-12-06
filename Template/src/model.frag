
#version 410 core

in vec2 TexCoords;
out vec4 FragColor;

uniform sampler2D texture_diffuse1;
uniform bool hasTexture;

void main()
{
    if (hasTexture)
    {
        FragColor = texture(texture_diffuse1, TexCoords);
    }
    else
    {
        // Temporary dark material for meshes with no assigned texture.
        FragColor = vec4(0.04, 0.045, 0.055, 1.0);
    }
}
