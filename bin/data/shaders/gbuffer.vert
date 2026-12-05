#version 150

uniform mat4 modelViewProjectionMatrix;
uniform mat4 modelMatrix;

in vec4 position;
in vec3 normal;

out vec3 worldPosition;
out vec3 worldNormal;

void main() {
    mat3 normalMatrix = transpose(inverse(mat3(modelMatrix)));
    worldPosition = (modelMatrix * position).xyz;
    worldNormal = normalMatrix * normal;
    gl_Position = modelViewProjectionMatrix * position;
}
