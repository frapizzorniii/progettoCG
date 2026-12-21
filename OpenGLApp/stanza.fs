#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

// MATERIALE
struct Material {
    vec3 diffuse;
    vec3 specular;
    float shininess;
};

// LUCI PUNTIFORMI 
struct PointLight {
    vec3 position;
    vec3 color;
    float constant;
    float linear;
    float quadratic;
};

#define NUM_LUCI 2

uniform Material material;
uniform PointLight luci[NUM_LUCI];
uniform vec3 ambient;
uniform vec3 viewPos;

uniform sampler2D texture_diffuse1;
uniform bool hasTexture;
uniform float alpha;
uniform vec3 emissive;

void main()
{
    vec3 baseColor = hasTexture ? texture(texture_diffuse1, TexCoords).rgb : material.diffuse;

    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);

    // ambient
    vec3 result = ambient * baseColor;

    for (int i = 0; i < NUM_LUCI; i++)
    {
        // diffuse
        vec3 lightDir = normalize(luci[i].position - FragPos);
        float diff = max(dot(norm, lightDir), 0.0);
        vec3 diffuse = luci[i].color * (diff * baseColor);

        // specular
        vec3 reflectDir = reflect(-lightDir, norm);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
        vec3 specular = luci[i].color * (spec * material.specular);

        // attenuazione con la distanza
        float distance = length(luci[i].position - FragPos);
        float attenuation = 1.0 / (luci[i].constant + luci[i].linear * distance + luci[i].quadratic * (distance * distance));

        result += attenuation * (diffuse + specular);
    }

    result += emissive;
    FragColor = vec4(result, alpha);
}