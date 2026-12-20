#version 330 core

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

out vec4 FragColor;

uniform vec3 lightPos;
uniform vec3 viewPos;
uniform vec3 objectColor;

uniform sampler2D texture_diffuse1;
uniform bool hasTexture;

void main()
{
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);

    float ambient = 0.2;
    float diffuse = max(dot(norm, lightDir), 0.0);

    vec3 color = objectColor;

    if(hasTexture)
        color = texture(texture_diffuse1, TexCoords).rgb;

    vec3 result = vec3(ambient + diffuse) * color;

    FragColor = vec4(result, 1.0);
}