#version 450
// GPL-3.0. linux/test_slang.c's second pass: every other output row at half brightness (a two-pass preset).
layout(push_constant) uniform Push { vec4 SourceSize; vec4 OutputSize; } params;
layout(std140, set = 0, binding = 0) uniform UBO { mat4 MVP; } global;
#pragma stage vertex
layout(location = 0) in vec4 Position;
layout(location = 1) in vec2 TexCoord;
layout(location = 0) out vec2 vTexCoord;
void main() { gl_Position = global.MVP * Position; vTexCoord = TexCoord; }
#pragma stage fragment
layout(location = 0) in vec2 vTexCoord;
layout(location = 0) out vec4 FragColor;
layout(set = 0, binding = 2) uniform sampler2D Source;
void main() {
  vec3 c = texture(Source, vTexCoord).rgb;
  float row = floor(vTexCoord.y * params.OutputSize.y);
  FragColor = vec4(mod(row, 2.0) < 1.0 ? c : c * 0.5, 1.0);
}
