#version 450

layout (location = 0) in vec4 fragColor;
layout (location = 1) in vec2 fragTexCoord;
layout (location = 2) in vec3 fragPosition;
layout (location = 3) in vec3 fragNormal;

layout (set = 1, binding = 0) uniform sampler2D baseColorSampler;

layout (location = 0) out vec4 outColor;

void main() {
    vec4 baseColor = texture(baseColorSampler, fragTexCoord);
    outColor = fragColor * baseColor;
}