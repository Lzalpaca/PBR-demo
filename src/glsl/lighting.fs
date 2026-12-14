#version 430 core
in vec2 TexCoords;

out vec4 FragColor;

uniform sampler2D gPositionDepth;
uniform sampler2D gNormal;
uniform sampler2D gBaseColorAO;
uniform sampler2D gMMSOR;
uniform vec3 viewPos;
uniform sampler2D shadowMap;
uniform mat4 lightSpaceMatrix;
uniform mat4 view;
uniform int screenWidth;
uniform int screenHeight;
uniform int clusterCountX;
uniform int clusterCountY;
uniform int clusterCountZ;
uniform float nearPlane;
uniform float farPlaneCluster;

const float PI = 3.14159265359;

struct PointLight {
    vec4 positionRadius;
    vec4 color;
    vec4 attenuation;
};

struct DirLight
{
    vec3 direction;
    vec3 color;
};
uniform DirLight dirLight;

struct ClusterRecord
{
    uint offset;
    uint count;
};

layout(std430, binding = 0) readonly buffer LightBuffer
{
    PointLight lights[];
};

layout(std430, binding = 1) readonly buffer ClusterBuffer
{
    ClusterRecord clusters[];
};

layout(std430, binding = 2) readonly buffer LightIndexBuffer
{
    uint lightIndices[];
};

struct EnvLight {
    samplerCube irradianceMap;
    samplerCube prefilterMap;
    sampler2D brdfLUTMap;
    bool irradianceMap_valid;
    bool prefilterMap_valid;
    bool brdfLUTMap_valid;
};
uniform EnvLight envLight;

vec3 CalcPointLight(PointLight light, vec3 N, vec3 fragPos, vec3 baseColor, float metallic, float roughness);
vec3 CalcDirLight(DirLight light, vec3 N, vec3 fragPos, vec3 baseColor, float metallic, float roughness);
vec3 CalcEnvLight(vec3 N, vec3 V, vec3 baseColor, float metallic, float roughness);
float CalcDirectionalShadow(vec3 fragPos, vec3 N, vec3 L);
vec3 fresnelSchlick(float cosTheta, vec3 F0);
float DistributionGGX(vec3 N, vec3 H, float roughness);
float GeometrySchlickGGX(float NdotV, float roughness);
float GeometrySmith(vec3 N, vec3 V, vec3 L, float roughness);

void main()
{
    vec3 FragPos = texture(gPositionDepth, TexCoords).rgb;
    if (dot(FragPos, FragPos) < 1e-8) discard;
    vec3 N = normalize(texture(gNormal, TexCoords).rgb);
    vec4 BaseColorAO = texture(gBaseColorAO, TexCoords);
    vec3 BaseColor = BaseColorAO.rgb;
    float AO = BaseColorAO.a;
    vec4 MMSOR = texture(gMMSOR, TexCoords);
    float Metallic = clamp(MMSOR.r, 0.0, 1.0);
    float Roughness = clamp(MMSOR.a, 0.05, 1.0);
    vec3 V = normalize(viewPos - FragPos);

    vec3 result = CalcEnvLight(N, V, BaseColor, Metallic, Roughness) * AO;
    result += CalcDirLight(dirLight, N, FragPos, BaseColor, Metallic, Roughness);
    vec3 viewSpacePosition = vec3(view * vec4(FragPos, 1.0));
    float viewDepth = clamp(-viewSpacePosition.z, nearPlane, farPlaneCluster);
    int tileX = min(int(gl_FragCoord.x) / 16, clusterCountX - 1);
    int tileY = min(int(gl_FragCoord.y) / 16, clusterCountY - 1);
    int slice = int(log(viewDepth / nearPlane) / log(farPlaneCluster / nearPlane) * float(clusterCountZ));
    slice = clamp(slice, 0, clusterCountZ - 1);
    uint clusterIndex = uint(tileX + tileY * clusterCountX + slice * clusterCountX * clusterCountY);
    ClusterRecord cluster = clusters[clusterIndex];
    for (uint i = 0u; i < cluster.count; ++i)
    {
        uint lightIndex = lightIndices[cluster.offset + i];
        result += CalcPointLight(lights[lightIndex], N, FragPos, BaseColor, Metallic, Roughness);
    }

    FragColor = vec4(result, 1.0);
    // FragColor = vec4(N * 0.5 + 0.5, 1.0);
}

vec3 CalcPointLight(PointLight light, vec3 N, vec3 fragPos, vec3 baseColor, float metallic, float roughness)
{
    vec3 lightPosition = light.positionRadius.xyz;
    vec3 V = normalize(viewPos - fragPos);
    vec3 L = normalize(lightPosition - fragPos);
    vec3 H = normalize(V + L);

    float distance    = length(lightPosition - fragPos);
    float attenuation = 1.0 / (light.attenuation.x + light.attenuation.y * distance + light.attenuation.z * (distance * distance));
    vec3 radiance = light.color.rgb * attenuation;

    vec3 F0 = mix(vec3(0.04), baseColor, metallic);
    vec3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);
    float NDF = DistributionGGX(N, H, roughness);
    float G = GeometrySmith(N, V, L, roughness);
    vec3 numerator = NDF * G * F;
    float denominator = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0) + 0.0001;
    vec3 specular = numerator / denominator;

    vec3 kS = F;
    vec3 kD = vec3(1.0) - kS;
    kD *= 1.0 - metallic;

    float NdotL = max(dot(N, L), 0.0);
    vec3 Lo = (kD * baseColor / PI + specular) * radiance * NdotL;

    return Lo;
}

vec3 CalcDirLight(DirLight light, vec3 N, vec3 fragPos, vec3 baseColor, float metallic, float roughness)
{
    vec3 V = normalize(viewPos - fragPos);
    vec3 L = normalize(-light.direction);
    vec3 H = normalize(V + L);

    vec3 F0 = mix(vec3(0.04), baseColor, metallic);
    vec3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);
    float NDF = DistributionGGX(N, H, roughness);
    float G = GeometrySmith(N, V, L, roughness);
    vec3 numerator = NDF * G * F;
    float denominator = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0) + 0.0001;
    vec3 specular = numerator / denominator;

    vec3 kS = F;
    vec3 kD = (vec3(1.0) - kS) * (1.0 - metallic);
    float NdotL = max(dot(N, L), 0.0);
    vec3 Lo = (kD * baseColor / PI + specular) * light.color * NdotL;
    float shadow = CalcDirectionalShadow(fragPos, N, L);
    return Lo * (1.0 - shadow);
}

vec3 CalcEnvLight(vec3 N, vec3 V, vec3 baseColor, float metallic, float roughness)
{
    if (!(envLight.irradianceMap_valid && envLight.prefilterMap_valid && envLight.brdfLUTMap_valid)) return vec3(0.0);

    const float MAX_REFLECTION_LOD = 4.0;

    vec3 F0 = mix(vec3(0.04), baseColor, metallic);
    vec3 F = fresnelSchlick(max(dot(N, V), 0.0), F0);
    vec3 kS = F;
    vec3 kD = (vec3(1.0) - kS) * (1.0 - metallic);

    vec3 irradiance = texture(envLight.irradianceMap, N).rgb;
    vec3 diffuse = irradiance * baseColor;

    vec3 R = reflect(-V, N);
    vec3 prefilteredColor = textureLod(envLight.prefilterMap, R, roughness * MAX_REFLECTION_LOD).rgb;
    vec2 envBRDF = texture(envLight.brdfLUTMap, vec2(max(dot(N, V), 0.0), roughness)).rg;
    vec3 specular = prefilteredColor * (F * envBRDF.x + envBRDF.y);

    return kD * diffuse + specular;
}

float CalcDirectionalShadow(vec3 fragPos, vec3 N, vec3 L)
{
    vec4 fragPosLightSpace = lightSpaceMatrix * vec4(fragPos, 1.0);
    vec3 projectedCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projectedCoords = projectedCoords * 0.5 + 0.5;
    if (projectedCoords.z > 1.0 || projectedCoords.x < 0.0 || projectedCoords.x > 1.0 ||
        projectedCoords.y < 0.0 || projectedCoords.y > 1.0)
        return 0.0;

    float currentDepth = projectedCoords.z;
    float bias = max(0.0015 * (1.0 - dot(N, L)), 0.0005);
    vec2 texelSize = 1.0 / vec2(textureSize(shadowMap, 0));
    float shadow = 0.0;
    for (int x = -1; x <= 1; ++x)
    {
        for (int y = -1; y <= 1; ++y)
        {
            float closestDepth = texture(shadowMap, projectedCoords.xy + vec2(x, y) * texelSize).r;
            shadow += currentDepth - bias > closestDepth ? 1.0 : 0.0;
        }
    }
    return shadow / 9.0;
}

vec3 fresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

float DistributionGGX(vec3 N, vec3 H, float roughness)
{
    float a = roughness*roughness;
    float a2 = a*a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH*NdotH;
    float num = a2;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;
    return num / denom;
}

float GeometrySchlickGGX(float NdotV, float roughness)
{
    float r = (roughness + 1.0);
    float k = (r*r) / 8.0;
    float num = NdotV;
    float denom = NdotV * (1.0 - k) + k;
    return num / denom;
}

float GeometrySmith(vec3 N, vec3 V, vec3 L, float roughness)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx2 = GeometrySchlickGGX(NdotV, roughness);
    float ggx1 = GeometrySchlickGGX(NdotL, roughness);
    return ggx1 * ggx2;
}
