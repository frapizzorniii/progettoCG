#version 330 core
out vec4 FragColor;

in vec2 TexCoords;

uniform sampler2D texture_diffuse1;
uniform bool hasTexture;
uniform vec3 colore;

void main()
{
    if (hasTexture)
    {
        vec4 c = texture(texture_diffuse1, TexCoords);
        if (c.a < 0.1)
            discard;        // parti trasparenti dell'anello di Saturno
        FragColor = c;
    }
    else
    {
        FragColor = vec4(colore, 1.0);
    }
}
