#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

// SORGENTE LUMINOSA 
uniform sampler2D texture_diffuse1;
uniform vec3 viewPos;
uniform vec3 coloreLuce;    // stesso colore della luce emessa
uniform float intensita;    // luminosita' della superficie

void main()
{
    vec3 base = texture(texture_diffuse1, TexCoords).rgb;

    // bordo piu' luminoso: dove la superficie e' di taglio rispetto alla camera
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    float bordo = pow(1.0 - max(dot(norm, viewDir), 0.0), 2.0);

    vec3 colore = base * intensita + coloreLuce * bordo * 0.8;
    FragColor = vec4(colore, 1.0);
}
