#version 460 core

in vec3 worldPosition;
in vec3 worldNormal;
in vec2 texCoord;

const int DIRECTIONAL = 0;
const int POINT = 1;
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

layout(binding = 0) uniform sampler2D diffuseMap;
layout(binding = 1) uniform sampler2D specularMap;

layout (location = 3) uniform float shininess;
layout (location = 4) uniform float specularStrength;
layout (location = 5) uniform int lightCount;
layout (location = 6) uniform vec3 cameraPosition;
layout (location = 7) uniform Light lights[MAX_LIGHTS];

out vec4 fragColor;

vec3 phong(Light light, vec3 color, vec3 specularColor, vec3 N, vec3 V) {
    vec3 L = -light.direction;
    float attenuation = 1.0;
    if (light.type == POINT || light.type == SPOT) {
        vec3 offset = light.position - worldPosition;
        float distanceToLight = length(offset);
        L = offset / max(distanceToLight, 0.0001);
        attenuation = 1.0 / (1.0 + 0.09 * distanceToLight + 0.032 * distanceToLight * distanceToLight);

        if (light.type == SPOT) {
            float alignment = dot(-L, light.direction);
            attenuation *= smoothstep(light.outerCos, light.innerCos, alignment);
        }
    }

    float diffuse = max(dot(N, L), 0.0);
    float specular = 0.0;
    if (diffuse > 0.0) {
        vec3 R = reflect(-L, N);
        specular = pow(max(dot(V, R), 0.0), shininess);
    }

    return light.color * attenuation * (color * 0.85 * diffuse + specularColor * specular);
}

void main() {
    vec3 color = texture(diffuseMap, texCoord).rgb;
    vec3 specularColor = texture(specularMap, texCoord).rgb * specularStrength;
    vec3 N = normalize(worldNormal);
    vec3 V = normalize(cameraPosition - worldPosition);

    vec3 lighting = 0.15 * color;
    for (int i = 0; i < lightCount; ++i)
        lighting += phong(lights[i], color, specularColor, N, V);

    fragColor = vec4(lighting, 1.0);
}
