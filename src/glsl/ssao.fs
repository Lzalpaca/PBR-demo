#version 330 core
in vec2 TexCoords;

out float FragColor;

uniform sampler2D gPositionAO;
uniform sampler2D gNormal;
uniform sampler2D noiseTexture;
uniform vec3 samples[64];
uniform mat4 view;
uniform mat4 projection;

const vec2 noiseScale = vec2(800.0 / 4.0 , 600.0 / 4.0);
const int kernelSize = 64;
const float radius = 1.0;
const float bias = 0.02;

void main()
{
	vec3 fragPos = texture(gPositionAO, TexCoords).rgb;
	vec3 normal = normalize(vec3(view * vec4(texture(gNormal, TexCoords).rgb, 1.0)));
	vec3 randomVec = texture(noiseTexture, TexCoords * noiseScale).rgb;
	vec3 tangent = normalize(randomVec - normal * dot(randomVec, normal));
	vec3 bitangent = cross(normal, tangent);
	mat3 TBN = mat3(tangent, bitangent, normal);

	float occlusion = 0.0;
	float bakedAO = texture(gPositionAO, TexCoords).a;
	if (bakedAO < 0.6)
	{
		occlusion = 2 * bakedAO;
	}
	else if (bakedAO > 0.9)
	{
		occlusion = 1;
	}
	else 
	{
		vec3 viewFragPos = 	vec3(view * vec4(fragPos, 1.0));
		for (int i = 0; i < kernelSize; i++)
		{
			vec3 sample = viewFragPos + TBN * samples[i] * radius;
			vec4 offset = projection * vec4(sample, 1.0);
			offset.xyz /= offset.w;
			offset.xyz = offset.xyz * 0.5 + 0.5;
			vec3 offsetPos = texture(gPositionAO, offset.xy).rgb;
			offsetPos = vec3(view * vec4(offsetPos, 1.0));
			float rangeCheck = smoothstep(0.0, 1.0, radius / abs(viewFragPos .z - offsetPos.z));
			occlusion += (offsetPos.z - bias >= sample.z ? 1.0 : 0.0) * rangeCheck;
		}

		occlusion = 1.0 - (occlusion / kernelSize);
	}

	FragColor = occlusion;
}