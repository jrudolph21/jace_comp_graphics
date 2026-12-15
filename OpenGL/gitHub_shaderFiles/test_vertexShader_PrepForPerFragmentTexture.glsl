#version 330 core
layout(location = 0) in vec3 in_Position;
layout(location = 1) in vec3 in_Normal;
layout(location = 2) in vec2 in_TexCoord;

out vec4 normal;
out vec3 fragPos;
out vec3 worldPos;
out vec2 tCoord;

uniform mat4 projMatrix;
uniform mat4 viewMatrix;
uniform mat4 modelMatrix;
uniform mat4 normalMatrix;

void main(void)
{
    vec4 world = modelMatrix * vec4(in_Position, 1.0);
    vec4 pos = viewMatrix * world;
    worldPos = world.xyz;
    fragPos = pos.xyz;
    normal = normalMatrix * vec4(in_Normal, 0.0);
    tCoord = in_TexCoord;
    gl_Position = projMatrix * pos;
}
