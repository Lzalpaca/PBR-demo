#version 330 core
in vec2 TexCoords;

out float fragColor;
uniform sampler2D gNormal;
uniform sampler2D ssaoInput;

void main() 
{
	vec3 Normal = texture(gNormal, TexCoords).xyz;
	vec2 texelSize = 1.0 / vec2(textureSize(ssaoInput, 0));

	float result = 0.0;
	for (int x = -1; x < 2; ++x)
	{
		for (int y = -1; y < 2; ++y)
		{
			vec2 offset = vec2(float(x), float(y)) * texelSize;
			vec3 sampleNormal = texture(gNormal, TexCoords + offset).xyz;
			float NormalDiff = normalize(dot(Normal, sampleNormal));
			result += texture(ssaoInput, TexCoords + offset).r * NormalDiff;
		}
	}
	fragColor = result / (3.0 * 3.0);
}