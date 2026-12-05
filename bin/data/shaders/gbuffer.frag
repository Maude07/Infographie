#version 150

in vec3 worldPosition;
in vec3 worldNormal;

uniform vec3 albedo;
uniform float shininess;

out vec4 outAlbedo;
out vec4 outNormal;
out vec4 outPosition;

void main() {
    vec3 normal = worldNormal;
    float lengthSquared = dot(normal, normal);
    normal = lengthSquared > 1e-8 ? normal * inversesqrt(lengthSquared) : vec3(0.0, 0.0, 1.0);

    outAlbedo = vec4(albedo, shininess);
    outNormal = vec4(normal, 1.0);
    outPosition = vec4(worldPosition, 1.0);
}
