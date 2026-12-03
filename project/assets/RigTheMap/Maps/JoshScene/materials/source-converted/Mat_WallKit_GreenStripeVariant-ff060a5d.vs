[OPENGL VERSION]
// Source-derived SG_SMEO_Master material adapter; generated.
[CANIS SKINNING]

layout (location = 0) in vec3 vertexPosition;
layout (location = 1) in vec3 vertexNormal;
layout (location = 2) in vec2 vertexUV;
layout (location = 3) in mat4 instanceM;
layout (location = 7) in vec4 vertexLighting;

uniform mat4 P;
uniform mat4 V;
uniform mat4 M;
uniform bool useInstanceMatrix;
#ifndef GL_ES
uniform bool canisUseScenarioLighting;
uniform samplerBuffer canisLightingScenarioData;
uniform int canisLightingScenarioFrom, canisLightingScenarioTo;
uniform float canisLightingScenarioBlend;
vec3 CanisBakedLighting(vec3 fallbackLighting) {
    if (!canisUseScenarioLighting) return fallbackLighting;
    vec3 a=texelFetch(canisLightingScenarioData,canisLightingScenarioFrom+gl_VertexID).rgb;
    if(canisLightingScenarioBlend<=0.) return a;
    vec3 b=texelFetch(canisLightingScenarioData,canisLightingScenarioTo+gl_VertexID).rgb;
    if(canisLightingScenarioBlend>=1.) return b;
    return mix(a,b,canisLightingScenarioBlend);
}
#else
vec3 CanisBakedLighting(vec3 fallbackLighting) { return fallbackLighting; }
#endif

out vec3 fragmentNormal;
out vec2 fragmentUV;
out vec2 sourceObjectScale;
out vec3 fragmentWorldPos;
out vec3 fragmentBakedLighting;

void main()
{
    mat4 modelMatrix = useInstanceMatrix ? instanceM : M;
    vec3 position = vertexPosition;
    vec3 normal = vertexNormal;
    CanisSkin(position, normal);
    vec4 worldPos = modelMatrix * vec4(position, 1.0);
    mat3 normalMatrix = mat3(transpose(inverse(modelMatrix)));
    fragmentNormal = normalize(normalMatrix * normal);
    fragmentUV = vec2(vertexUV.x, vertexUV.y);
    sourceObjectScale = vec2(length(modelMatrix[0].xyz), length(modelMatrix[1].xyz));
    fragmentWorldPos = worldPos.xyz;
    fragmentBakedLighting = CanisBakedLighting(vertexLighting.rgb);

    gl_Position = P * V * worldPos;
}
