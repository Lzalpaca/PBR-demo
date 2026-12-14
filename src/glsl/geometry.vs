#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;
layout (location = 3) in vec4 aTangent;

out VS_OUT
{
    vec3 FragPos;
    vec2 TexCoords;
    mat3 TBN;
    vec4 CurrentClipPos;
    vec4 PreviousClipPos;
} vs_out;

uniform int reverse_normals;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 previousViewProjection;
uniform mat4 previousModel;

void main()
{
    vec4 localPosition = vec4(aPos, 1.0);
    vs_out.CurrentClipPos = projection * view * model * localPosition;
    vs_out.PreviousClipPos = previousViewProjection * previousModel * localPosition;
    gl_Position = vs_out.CurrentClipPos;
    vs_out.FragPos = vec3(model * localPosition);
    int sign = reverse_normals == 1 ? -1 : 1;
    mat3 NormalMatrix = mat3(transpose(inverse(model)));
    vec3 N = NormalMatrix * aNormal * sign;
    vs_out.TexCoords = aTexCoords;
    vec3 T = NormalMatrix * aTangent.xyz * sign;
    N = normalize(N);
    T = T - N * dot(N, T);
    if (length(T) > 1e-5)
        T = normalize(T);
    else
    {
        vec3 reference = abs(N.y) < 0.999 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0);
        T = normalize(cross(reference, N));
    }
    vec3 B = cross(N, T) * (aTangent.w >= 0 ? 1 : -1);
    vs_out.TBN = mat3(T, B, N);
}
