#version 300 es
precision highp float;
precision highp int;
layout(location=0) out highp ivec4 result0;
layout(location=1) out highp ivec4 result1;
void main() {
    int x = int(gl_FragCoord.x);
    int y = int(gl_FragCoord.y);
    ivec2 q = ivec2(2*x-y-5, 2*y-x-5);
    ivec2 di = ivec2(1 << ((x+y)%3), 1 << ((x+2*y+1)%3));
    vec2 a = vec2(q) * 0.25;
    vec2 d = vec2(di);
    vec2 whole;
    vec2 fraction = modf(a, whole);
    vec2 remainder = mod(a, d);
    result0 = ivec4(ivec2(remainder*4.0), ivec2(fraction*4.0));
    result1 = ivec4(ivec2(whole), ivec2((whole+fraction)*4.0));
}
