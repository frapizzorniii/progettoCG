#version 330 core

in vec2 TexCoords;
out vec4 FragColor;

uniform sampler2D menuTexture;
uniform bool hover;

void main()
{
	vec4 color = texture(menuTexture, TexCoords);

	if(hover)
	color.rgb = mix(color.rgb, vec3(1.0), 0.4);

	FragColor = color;
}