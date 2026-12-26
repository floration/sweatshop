#version 450
layout(location=0) in vec4 c; layout(location=0) out vec4 o; void main() { o = vec4(c.rgb*abs(c.a), max(c.a, 0.0)); }   // a below zero: light added on top (the glow round the LCD text) instead of paint
