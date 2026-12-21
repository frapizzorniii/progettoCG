#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;
in vec3 LocalPos;

// SORGENTI LUMINOSE: tipo 1 = schermo della TV, tipo 2 = lava della lampada
uniform int tipo;
uniform sampler2D texture_diffuse1;
uniform vec3 viewPos;
uniform float intensita;

void main()
{
    if (tipo == 1)
    {
        FragColor = vec4(texture(texture_diffuse1, TexCoords).rgb * intensita, 1.0);
        return;
    }

    // lava: sfumatura tra due arancioni che cambia sulla superficie
    float n = sin(LocalPos.x * 3.1 + LocalPos.y * 2.3) * sin(LocalPos.z * 2.7 - LocalPos.y * 1.7);
    vec3 colore = mix(vec3(1.0, 0.42, 0.30), vec3(1.0, 0.78, 0.60), 0.5 + 0.5 * n);

    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    colore *= 0.75 + 0.45 * pow(max(dot(norm, viewDir), 0.0), 0.6);

    FragColor = vec4(colore * intensita, 1.0);
}
