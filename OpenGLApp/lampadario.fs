#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

// MATERIALE 
struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};

// LUCE PRINCIPALE: il sole, luce puntiforme 
struct Light {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;

    float constant;
    float linear;
    float quadratic;
};

// LUCE DI RIEMPIMENTO: luce debole della stanza, direzionale
struct DirLight {
    vec3 direction;
    vec3 diffuse;
    vec3 specular;
};

uniform Material material;
uniform Light light;
uniform DirLight fillLight;
uniform vec3 viewPos;

uniform sampler2D texture_diffuse1;
uniform bool hasTexture;

void main()
{
    // colore della superficie: texture del pianeta, oppure bianco 
    vec4 texColor = hasTexture ? texture(texture_diffuse1, TexCoords) : vec4(1.0);
    if (texColor.a < 0.1)
        discard;                         // parti trasparenti dell'anello di Saturno
    vec3 baseColor = texColor.rgb;

    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);

    // 1) SOLE: ambient + diffuse + specular (Phong) 
    // ambient
    vec3 ambient = light.ambient * material.ambient * baseColor;

    // diffuse
    vec3 lightDir = normalize(light.position - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = light.diffuse * (diff * material.diffuse * baseColor);

    // specular
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    vec3 specular = light.specular * (spec * material.specular);

    // attenuazione: i pianeti lontani dal sole ricevono meno luce
    float distance = length(light.position - FragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));
    diffuse *= attenuation;
    specular *= attenuation;

    // 2) LUCE DELLA STANZA: diffuse + specular 
    vec3 fillDir = normalize(-fillLight.direction);
    float fillDiff = max(dot(norm, fillDir), 0.0);
    vec3 fillReflect = reflect(-fillDir, norm);
    float fillSpec = pow(max(dot(viewDir, fillReflect), 0.0), material.shininess);
    vec3 fill = fillLight.diffuse * (fillDiff * material.diffuse * baseColor)
              + fillLight.specular * (fillSpec * material.specular);

    vec3 result = ambient + diffuse + specular + fill;
    FragColor = vec4(result, texColor.a);
}
