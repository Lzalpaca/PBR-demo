#version 330 core
in vec2 TexCoords;

layout (location = 0) out vec4 FragColor;
layout (location = 1) out float HistoryDepth;
layout (location = 2) out vec3 HistoryNormal;

uniform sampler2D currentHDRTexture;
uniform sampler2D historyTexture;
uniform sampler2D gPositionDepth;
uniform sampler2D gVelocity;
uniform sampler2D previousHistoryDepth;
uniform sampler2D gNormal;
uniform sampler2D previousHistoryNormal;
uniform vec2 inverseScreenSize;
uniform float historyWeight;
uniform bool historyValid;
uniform bool startAA;

vec3 RGBToYCoCg(vec3 color);
vec3 YCoCgToRGB(vec3 color);
void NeighborhoodBounds(vec2 uv, out vec3 neighborhoodMin, out vec3 neighborhoodMax);

void main()
{
    vec4 positionDepth = texture(gPositionDepth, TexCoords);
    float currentDepth = positionDepth.a;
    vec3 currentNormal = normalize(texture(gNormal, TexCoords).rgb);
    HistoryDepth = currentDepth;
    HistoryNormal = currentNormal;

    if (dot(positionDepth.rgb, positionDepth.rgb) < 1e-8)
    {
        FragColor = vec4(0.0);
        HistoryDepth = -1.0;
        HistoryNormal = vec3(0.0);
        return;
    }

    vec3 currentColor = texture(currentHDRTexture, TexCoords).rgb;
    if (!historyValid || !startAA)
    {
        FragColor = vec4(currentColor, 1.0);
        return;
    }

    vec2 velocity = texture(gVelocity, TexCoords).rg;
    vec2 historyUV = TexCoords - velocity;
    bool historyInBounds = historyUV.x >= 0.0 && historyUV.x <= 1.0 &&
                           historyUV.y >= 0.0 && historyUV.y <= 1.0;
    float previousDepth = historyInBounds ? texture(previousHistoryDepth, historyUV).r : -1.0;
    float depthDifference = abs(currentDepth - previousDepth);
    float relativeDepthDifference = depthDifference / max(max(currentDepth, previousDepth), 1e-4);
    bool depthValid = previousDepth > 0.0 && relativeDepthDifference <= 0.02;

    vec3 previousNormal = historyInBounds ? normalize(texture(previousHistoryNormal, historyUV).rgb) : vec3(0.0);
    bool normalValid = historyInBounds && dot(currentNormal, previousNormal) >= 0.8;

    if (!historyInBounds || !depthValid || !normalValid)
    {
        FragColor = vec4(currentColor, 1.0);
        return;
    }

    vec3 neighborhoodMin;
    vec3 neighborhoodMax;
    NeighborhoodBounds(TexCoords, neighborhoodMin, neighborhoodMax);
    vec3 historyColor = RGBToYCoCg(texture(historyTexture, historyUV).rgb);
    historyColor = clamp(historyColor, neighborhoodMin, neighborhoodMax);
    historyColor = YCoCgToRGB(historyColor);

    float motion = clamp(length(velocity) * 80.0, 0.0, 1.0);
    float blendWeight = historyWeight * (1.0 - motion);
    FragColor = vec4(mix(currentColor, historyColor, blendWeight), 1.0);
}

vec3 RGBToYCoCg(vec3 color)
{
    return vec3(
        color.r * 0.25 + color.g * 0.5 + color.b * 0.25,
        color.r * 0.5 - color.b * 0.5,
        -color.r * 0.25 + color.g * 0.5 - color.b * 0.25);
}

vec3 YCoCgToRGB(vec3 color)
{
    return vec3(
        color.x + color.y - color.z,
        color.x + color.z,
        color.x - color.y - color.z);
}

void NeighborhoodBounds(vec2 uv, out vec3 neighborhoodMin, out vec3 neighborhoodMax)
{
    neighborhoodMin = vec3(1e30);
    neighborhoodMax = vec3(-1e30);
    for (int y = -1; y <= 1; ++y)
    {
        for (int x = -1; x <= 1; ++x)
        {
            vec3 color = RGBToYCoCg(texture(
                currentHDRTexture,
                uv + vec2(x, y) * inverseScreenSize).rgb);
            neighborhoodMin = min(neighborhoodMin, color);
            neighborhoodMax = max(neighborhoodMax, color);
        }
    }
}