#version 150

const int MAX_LIGHTS = 8;
const int LIGHT_AMBIENT = 0;
const int LIGHT_DIRECTIONAL = 1;
const int LIGHT_POINT = 2;
const int LIGHT_SPOT = 3;

uniform sampler2D albedoTex;
uniform sampler2D normalTex;
uniform sampler2D positionTex;
uniform vec2 viewportSize;
uniform vec3 cameraPosition;

uniform int lightCount;
uniform int lightType[MAX_LIGHTS];
uniform vec3 lightPosition[MAX_LIGHTS];
uniform vec3 lightDirection[MAX_LIGHTS];
uniform vec3 lightColor[MAX_LIGHTS];
uniform vec3 lightAttenuation[MAX_LIGHTS];
uniform float lightSpotCosCutoff[MAX_LIGHTS];
uniform float lightSpotExponent[MAX_LIGHTS];

out vec4 outputColor;

void main() {
    vec2 uv = gl_FragCoord.xy / viewportSize;
    uv.y = 1.0 - uv.y;
    vec4 encodedNormal = texture(normalTex, uv);
    if (encodedNormal.a < 0.5) discard;

    vec3 albedo = texture(albedoTex, uv).rgb;
    float shininess = max(texture(albedoTex, uv).a * 128.0, 1.0);
    vec3 normal = normalize(encodedNormal.xyz);
    vec3 position = texture(positionTex, uv).xyz;
    vec3 viewDirection = normalize(cameraPosition - position);

    vec3 color = albedo * 0.12;
    for (int i = 0; i < MAX_LIGHTS; ++i) {
        if (i >= lightCount) break;

        if (lightType[i] == LIGHT_AMBIENT) {
            color += albedo * lightColor[i];
            continue;
        }

        vec3 lightVector;
        float attenuation = 1.0;
        if (lightType[i] == LIGHT_DIRECTIONAL) {
            lightVector = normalize(-lightDirection[i]);
        } else {
            vec3 toLight = lightPosition[i] - position;
            float distanceToLight = length(toLight);
            lightVector = toLight / max(distanceToLight, 0.0001);
            vec3 k = lightAttenuation[i];
            attenuation = 1.0 / max(
                k.x + k.y * distanceToLight + k.z * distanceToLight * distanceToLight, 0.0001);

            if (lightType[i] == LIGHT_SPOT) {
                float cosAngle = dot(-lightVector, normalize(lightDirection[i]));
                attenuation *= cosAngle >= lightSpotCosCutoff[i]
                    ? pow(max(cosAngle, 0.0), lightSpotExponent[i])
                    : 0.0;
            }
        }

        float diffuse = max(dot(normal, lightVector), 0.0);
        if (diffuse <= 0.0 || attenuation <= 0.0) continue;

        vec3 halfway = normalize(lightVector + viewDirection);
        float specular = 0.15 * pow(max(dot(normal, halfway), 0.0), shininess);
        color += (albedo * diffuse + specular) * lightColor[i] * attenuation;
    }

    outputColor = vec4(min(color, vec3(1.0)), 1.0);
}
