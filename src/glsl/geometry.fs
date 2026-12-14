#version 330 core
layout (location = 0) out vec4 gPositionDepth;
layout (location = 1) out vec3 gNormal;
layout (location = 2) out vec4 gBaseColorAO;
layout (location = 3) out vec4 gMMSOR;
layout (location = 4) out vec2 gVelocity;

in VS_OUT
{
    vec3 FragPos;
    vec2 TexCoords;
    mat3 TBN;
    vec4 CurrentClipPos;
    vec4 PreviousClipPos;
} fs_in;

uniform vec3 viewPos;
uniform vec3 groundCenter;
uniform float groundSize;
uniform float groundTextureScale;

struct Material{
    sampler2D texture_ao1;
    sampler2D texture_base_color1;
    sampler2D texture_height1;
    sampler2D texture_metallic1;
    sampler2D texture_metallic_smoothness1;
    sampler2D texture_normal1;
    sampler2D texture_opacity1;
    sampler2D texture_roughness1;
    bool texture_ao1_valid;
    bool texture_base_color1_valid;
    bool texture_height1_valid;
    bool texture_metallic1_valid;
    bool texture_metallic_smoothness1_valid;
    bool texture_normal1_valid;
    bool texture_opacity1_valid;
    bool texture_roughness1_valid;
};
uniform Material material;

struct GroundMaterial{
    sampler2D texture_ao;
    sampler2D texture_base_color;
    sampler2D texture_metallic;
    sampler2D texture_normal;
    sampler2D texture_roughness;
    bool texture_ao_valid;
    bool texture_base_color_valid;
    bool texture_metallic_valid;
    bool texture_normal_valid;
    bool texture_roughness_valid;
};
uniform GroundMaterial groundMaterial;
uniform bool groundMaterial_valid;

uniform float height_scale;
uniform float nearPlane;
uniform float farPlane;

float CalcLinearDepth(float ndcDepth);
vec2 CalcParallaxMapping(vec2 texCoords, vec3 viewDir);
vec3 CalcBaseColor(vec2 texCoords);
vec3 CalcNormal(vec2 texCoords);
vec4 CalcMMSOR(vec2 texCoords);
vec2 CalcGroundTexCoords();
vec3 CalcGroundNormal(vec2 texCoords);

void main()
{
    float ndcDepth = gl_FragCoord.z * 2.0 - 1.0;
    gPositionDepth = vec4(fs_in.FragPos, CalcLinearDepth(ndcDepth));
    vec2 currentNDC = fs_in.CurrentClipPos.xy / fs_in.CurrentClipPos.w;
    vec2 previousNDC = fs_in.PreviousClipPos.xy / fs_in.PreviousClipPos.w;
    gVelocity = (currentNDC - previousNDC) * 0.5;

    vec3 viewDir = normalize(viewPos - fs_in.FragPos);
    if (groundMaterial_valid)
    {
        vec2 groundTexCoords = CalcGroundTexCoords();
        gNormal = CalcGroundNormal(groundTexCoords);
        gBaseColorAO.rgb = groundMaterial.texture_base_color_valid ?
            texture(groundMaterial.texture_base_color, groundTexCoords).rgb : vec3(1.0);
        gBaseColorAO.a = groundMaterial.texture_ao_valid ?
            clamp(texture(groundMaterial.texture_ao, groundTexCoords).r, 0.0, 1.0) : 1.0;
        float metallic = groundMaterial.texture_metallic_valid ?
            clamp(texture(groundMaterial.texture_metallic, groundTexCoords).r, 0.0, 1.0) : 0.0;
        float roughness = groundMaterial.texture_roughness_valid ?
            clamp(texture(groundMaterial.texture_roughness, groundTexCoords).r, 0.04, 1.0) : 1.0;
        gMMSOR = vec4(metallic, 0.0, 1.0, roughness);
        return;
    }

    vec3 tangentViewDir = normalize(transpose(fs_in.TBN) * viewDir);
    vec2 texCoords = material.texture_height1_valid ? CalcParallaxMapping(fs_in.TexCoords, tangentViewDir) : fs_in.TexCoords;
    if (texCoords.x < 0.0 || texCoords.y < 0.0 || texCoords.x > 1.0 || texCoords.y > 1.0) discard;
    if (material.texture_opacity1_valid && texture(material.texture_opacity1, texCoords).r > 0.98) discard;

    gNormal = CalcNormal(texCoords);
    gBaseColorAO.rgb = CalcBaseColor(texCoords);
    gBaseColorAO.a = material.texture_ao1_valid ? clamp(texture(material.texture_ao1, texCoords).r, 0.0, 1.0) : 1.0;
    gMMSOR = CalcMMSOR(texCoords);
}

float CalcLinearDepth(float ndcDepth)
{
    return (2.0 * nearPlane * farPlane) /
        (farPlane + nearPlane - ndcDepth * (farPlane - nearPlane));
}

vec2 CalcParallaxMapping(vec2 texCoords, vec3 viewDir)
{
    const float minNumLayers = 8.0;
    const float maxNumLayers = 16.0;
    float numLayers = mix(maxNumLayers, minNumLayers, abs(dot(vec3(0.0, 0.0, 1.0), viewDir)));
    float layerDepth = 1.0 / numLayers;

    float currentLayerDepth = 0.0;
    vec2 P = viewDir.xy * height_scale;
    vec2 deltaTexCoords = P / numLayers;
    vec2 currentTexCoords = texCoords;
    float currentDepthMapValue = texture(material.texture_height1, currentTexCoords).r;

    while (currentLayerDepth < currentDepthMapValue)
    {
        currentTexCoords -= deltaTexCoords;
        currentDepthMapValue = texture(material.texture_height1, currentTexCoords).r;
        currentLayerDepth += layerDepth;
    }

    vec2 prevTexCoords = currentTexCoords + deltaTexCoords;
    float afterDepth = currentDepthMapValue - currentLayerDepth;
    float beforeDepth = texture(material.texture_height1, prevTexCoords).r - currentLayerDepth + layerDepth;
    float weight = afterDepth / (afterDepth - beforeDepth + 1e-6);
    return prevTexCoords * weight + currentTexCoords * (1.0 - weight);
}

vec3 CalcBaseColor(vec2 texCoords)
{
    if (!material.texture_base_color1_valid) return vec3(1.0);
    return texture(material.texture_base_color1, texCoords).rgb;
}

vec3 CalcNormal(vec2 texCoords)
{
    // return fs_in.TBN[2];
    if (!material.texture_normal1_valid) return fs_in.TBN[2];
    else
    {
        vec3 result = texture(material.texture_normal1, texCoords).rgb;
        result = normalize(result * 2.0 - 1.0);
        result = normalize(fs_in.TBN * result);
        return result;
    }
}

vec4 CalcMMSOR(vec2 texCoords)
{
    float metallic = material.texture_metallic1_valid ? clamp(texture(material.texture_metallic1, texCoords).r, 0.0, 1.0) : 0.0;
    float smoothness = material.texture_metallic_smoothness1_valid ? clamp(texture(material.texture_metallic_smoothness1, texCoords).a, 0.0, 1.0) : 0.0;
    float opacity = material.texture_opacity1_valid ? clamp(texture(material.texture_opacity1, texCoords).r, 0.0, 1.0) : 1.0;
    float roughness = material.texture_roughness1_valid ? clamp(texture(material.texture_roughness1, texCoords).r, 0.0, 1.0) : 1.0;
    return vec4(metallic, smoothness, opacity, roughness);
}

vec2 CalcGroundTexCoords()
{
    return (fs_in.FragPos.xz - groundCenter.xz) / (2.0 * groundSize) * groundTextureScale;
}

vec3 CalcGroundNormal(vec2 texCoords)
{
    if (!groundMaterial.texture_normal_valid) return normalize(fs_in.TBN[2]);
    vec3 tangentNormal = texture(groundMaterial.texture_normal, texCoords).rgb * 2.0 - 1.0;
    return normalize(fs_in.TBN * normalize(tangentNormal));
}
