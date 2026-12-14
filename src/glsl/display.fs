#version 330 core
in vec2 TexCoords;
out vec4 FragColor;

uniform sampler2D screenTexture;
uniform sampler2D historyDepth;

void main()
{
    if (texture(historyDepth, TexCoords).r < -0.5) discard;
    vec3 color = texture(screenTexture, TexCoords).rgb;
    color = color / (color + vec3(1.0));
    color = pow(color, vec3(1.0 / 2.2));
    FragColor = vec4(color, 1.0);
}
