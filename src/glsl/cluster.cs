#version 430 core

layout(local_size_x = 64) in;

struct PointLight
{
    vec4 positionRadius;
    vec4 color;
    vec4 attenuation;
};

struct ClusterRecord
{
    uint offset;
    uint count;
};

layout(std430, binding = 0) readonly buffer LightBuffer
{
    PointLight lights[];
};

layout(std430, binding = 1) buffer ClusterBuffer
{
    ClusterRecord clusters[];
};

layout(std430, binding = 2) buffer LightIndexBuffer
{
    uint lightIndices[];
};

uniform mat4 projection;
uniform mat4 inverseProjection;
uniform mat4 view;
uniform int screenWidth;
uniform int screenHeight;
uniform int clusterCountX;
uniform int clusterCountY;
uniform int clusterCountZ;
uniform float nearPlane;
uniform float farPlane;
uniform int lightCount;

struct Plane
{
    vec3 normal;
    float distance;
};

vec3 Unproject(vec2 screenUV, float viewDepth)
{
    vec4 clipPosition = projection * vec4(0.0, 0.0, -viewDepth, 1.0);
    float clipDepth = clipPosition.z / clipPosition.w;
    vec4 viewPosition = inverseProjection * vec4(screenUV * 2.0 - 1.0, clipDepth, 1.0);
    return viewPosition.xyz / viewPosition.w;
}

Plane MakePlane(vec3 a, vec3 b, vec3 c, vec3 insidePoint)
{
    Plane result;
    result.normal = normalize(cross(b - a, c - a));
    result.distance = dot(result.normal, a);
    if (dot(result.normal, insidePoint) - result.distance < 0.0)
    {
        result.normal = -result.normal;
        result.distance = -result.distance;
    }
    return result;
}

bool SphereIntersectsCluster(vec3 center, float radius, vec3 corners[8])
{
    vec3 insidePoint = vec3(0.0);
    for (int i = 0; i < 8; ++i)
        insidePoint += corners[i];
    insidePoint /= 8.0;

    Plane planes[6];
    planes[0] = MakePlane(corners[0], corners[4], corners[6], insidePoint); // left
    planes[1] = MakePlane(corners[1], corners[3], corners[7], insidePoint); // right
    planes[2] = MakePlane(corners[0], corners[1], corners[4], insidePoint); // bottom
    planes[3] = MakePlane(corners[2], corners[3], corners[6], insidePoint); // top
    planes[4] = MakePlane(corners[0], corners[1], corners[3], insidePoint); // near
    planes[5] = MakePlane(corners[4], corners[6], corners[7], insidePoint); // far

    for (int i = 0; i < 6; ++i)
    {
        if (dot(planes[i].normal, center) - planes[i].distance < -radius)
            return false;
    }
    return true;
}

void main()
{
    uint clusterIndex = gl_GlobalInvocationID.x;
    uint totalClusterCount = uint(clusterCountX * clusterCountY * clusterCountZ);
    if (clusterIndex >= totalClusterCount)
        return;

    uint clusterXY = uint(clusterCountX * clusterCountY);
    uint slice = clusterIndex / clusterXY;
    uint tileIndex = clusterIndex % clusterXY;
    uint tileX = tileIndex % uint(clusterCountX);
    uint tileY = tileIndex / uint(clusterCountX);

    vec2 minUV = vec2(
        float(tileX) / float(clusterCountX),
        float(tileY) / float(clusterCountY));
    vec2 maxUV = vec2(
        float(tileX + 1u) / float(clusterCountX),
        float(tileY + 1u) / float(clusterCountY));

    float sliceMin = float(slice) / float(clusterCountZ);
    float sliceMax = float(slice + 1u) / float(clusterCountZ);
    float depth0 = nearPlane * pow(farPlane / nearPlane, sliceMin);
    float depth1 = nearPlane * pow(farPlane / nearPlane, sliceMax);

    vec3 corners[8];
    corners[0] = Unproject(vec2(minUV.x, minUV.y), depth0);
    corners[1] = Unproject(vec2(maxUV.x, minUV.y), depth0);
    corners[2] = Unproject(vec2(minUV.x, maxUV.y), depth0);
    corners[3] = Unproject(vec2(maxUV.x, maxUV.y), depth0);
    corners[4] = Unproject(vec2(minUV.x, minUV.y), depth1);
    corners[5] = Unproject(vec2(maxUV.x, minUV.y), depth1);
    corners[6] = Unproject(vec2(minUV.x, maxUV.y), depth1);
    corners[7] = Unproject(vec2(maxUV.x, maxUV.y), depth1);

    uint lightOffset = clusterIndex * 64u;
    uint lightCountInCluster = 0u;
    for (int i = 0; i < lightCount; ++i)
    {
        vec3 lightPositionView = (view * vec4(lights[i].positionRadius.xyz, 1.0)).xyz;
        if (SphereIntersectsCluster(lightPositionView, lights[i].positionRadius.w, corners))
        {
            if (lightCountInCluster < 64u)
                lightIndices[lightOffset + lightCountInCluster] = uint(i);
            lightCountInCluster++;
        }
    }

    clusters[clusterIndex].offset = lightOffset;
    clusters[clusterIndex].count = min(lightCountInCluster, 64u);
}
