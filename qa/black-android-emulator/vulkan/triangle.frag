#version 450
layout(push_constant) uniform Color { vec4 value; } pc;
layout(location=0) out vec4 pixel;
void main() { pixel = pc.value; }
