#version 460 core

in vec3 worldPosition;
in vec3 worldNormal;
in vec4 worldTangent;
in vec2 texCoord;

const int DIRECTIONAL = 0;
const int SPOT = 2;
const int MAX_LIGHTS = 16;

struct Light {
    int type;
    vec3 color;
    vec3 position;
    vec3 direction;
    float innerCos;
    float outerCos;
};


layout(binding = 0) uniform sampler2D baseColorMap;
layout(binding = 1) uniform sampler2D metalRoughnessMap;
layout(binding = 2) uniform sampler2D normalMap;
layout(binding = 3) uniform sampler2D occlusionMap;
layout(binding = 4) uniform sampler2D emissiveMap;
layout(binding = 5) uniform samplerCube diffuseEnvironment;
layout(binding = 6) uniform samplerCube specularEnvironment;
layout(binding = 7) uniform sampler2D brdfMap;

layout(location = 3) uniform float metallicScale;
layout(location = 4) uniform float roughnessScale;
layout(location = 5) uniform int lightCount;
layout(location = 6) uniform vec3 cameraPosition;
layout(location = 7) uniform Light lights[MAX_LIGHTS];
layout(location = 104) uniform float environmentStrength;
layout(location = 105) uniform float exposure;

out vec4 fragColor;
const float PI = 3.14159265;

vec3 mappedNormal() {
    vec3 N = normalize(worldNormal);
    vec3 T = normalize(worldTangent.xyz - N * dot(N, worldTangent.xyz));
    vec3 B = cross(N, T) * worldTangent.w;
    vec3 normal = texture(normalMap, texCoord).xyz * 2.0 - 1.0;
    return normalize(mat3(T, B, N) * normal);
}

vec3 directLight(Light light, vec3 N, vec3 V, vec3 diffuse, vec3 f0, float r) {
    vec3 L = -light.direction;
    vec3 radiance = light.color;
    if (light.type != DIRECTIONAL) {
        vec3 offset = light.position - worldPosition;
        float distance2 = max(dot(offset, offset), 0.0001);
        L = offset * inversesqrt(distance2);
        radiance /= distance2;
        if (light.type == SPOT)
            radiance *= smoothstep(light.outerCos, light.innerCos, dot(-L, light.direction));
    }

    float nl = dot(N, L);
    if (nl <= 0.0) return vec3(0);
    float nv = max(dot(N, V), 0.001);
    vec3 H = normalize(V + L);
    float nh = clamp(dot(N, H), 0.0, 1.0);
    float vh = clamp(dot(V, H), 0.0, 1.0);

    // Cook-Torrance with GGX distribution, Schlick-GGX masking and Fresnel.
    float a2 = r * r * r * r;
    float d = nh * nh * (a2 - 1.0) + 1.0;
    float D = a2 / (PI * d * d);
    float k = (r + 1.0) * (r + 1.0) / 8.0;
    float G = (nl / mix(nl, 1.0, k)) * (nv / mix(nv, 1.0, k));
    vec3 F = f0 + (1.0 - f0) * pow(1.0 - vh, 5.0);
    vec3 specular = D * G * F / (4.0 * nv * nl);
    return ((1.0 - F) * diffuse / PI + specular) * radiance * nl;
}

vec3 indirectLight(vec3 N, vec3 V, vec3 diffuse, vec3 f0, float r) {
    float nv = clamp(dot(N, V), 0.0, 1.0);
    vec3 F = f0 + (max(vec3(1.0 - r), f0) - f0) * pow(1.0 - nv, 5.0);
    vec3 irradianceOverPi = texture(diffuseEnvironment, N).rgb;
    float lod = r * (textureQueryLevels(specularEnvironment) - 1);
    vec3 reflection = textureLod(specularEnvironment, reflect(-V, N), lod).rgb;
    vec2 brdf = texture(brdfMap, vec2(nv, r)).rg;
    float ao = texture(occlusionMap, texCoord).r;
    return ((1.0 - F) * diffuse * irradianceOverPi + reflection * (f0 * brdf.x + brdf.y)) * ao;
}

void main() {
    vec3 baseColor = texture(baseColorMap, texCoord).rgb;
    vec2 mr = texture(metalRoughnessMap, texCoord).bg;
    float metallic = mr.x * metallicScale;
    float roughness = clamp(mr.y * roughnessScale, 0.045, 1.0);
    vec3 diffuse = baseColor * (1.0 - metallic);
    vec3 f0 = mix(vec3(0.04), baseColor, metallic);
    vec3 N = mappedNormal();
    vec3 V = normalize(cameraPosition - worldPosition);

    vec3 color = texture(emissiveMap, texCoord).rgb;
    if (environmentStrength > 0.0)
        color += environmentStrength * indirectLight(N, V, diffuse, f0, roughness);
    for (int i = 0; i < lightCount; ++i)
        color += directLight(lights[i], N, V, diffuse, f0, roughness);

    // ACES filmic fit. The framebuffer performs linear-to-sRGB conversion.
    vec3 x = color * exposure;
    vec3 mapped = (x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14);
    fragColor = vec4(clamp(mapped, 0.0, 1.0), 1.0);
}
