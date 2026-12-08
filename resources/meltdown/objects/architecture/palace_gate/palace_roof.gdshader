shader_type spatial;
render_mode cull_disabled, ambient_light_disabled, specular_disabled;
varying vec2 roof_uv;

#include "res://resources/meltdown/rendering/cel_light.gdshaderinc"

float roof_height(vec2 p)
{
    vec2 edge = abs(p) / vec2(7.0, 2.8);
    float slope = clamp(min(1.0 - edge.y, (1.0 - edge.x) * 2.4), 0.0, 1.0);
    return 1.75 * slope * slope + 0.68 * pow(edge.x, 4.0) * (0.4 + edge.y);
}

void vertex()
{
    vec2 p = VERTEX.xz;
    roof_uv = p;
    VERTEX.y += roof_height(p);
    vec2 sample_offset = vec2(0.05, 0.0);
    NORMAL = normalize(vec3(roof_height(p - sample_offset) - roof_height(p + sample_offset),
        2.0 * sample_offset.x, roof_height(p - sample_offset.yx) - roof_height(p + sample_offset.yx)));
}

void fragment()
{
    vec2 tile = roof_uv * vec2(4.13, 3.0);
    vec2 spacing = fwidth(tile);
    float ridge = smoothstep(0.55, 0.72, cos(tile.x * TAU));
    float course = 1.0 - smoothstep(0.02, 0.02 + max(0.01, spacing.y), abs(fract(tile.y + 0.5) - 0.5));
    ridge *= 1.0 - smoothstep(0.15, 0.55, spacing.x);
    course *= 1.0 - smoothstep(0.08, 0.36, spacing.y);
    vec3 slate = mix(vec3(0.040, 0.117, 0.28), vec3(0.095, 0.225, 0.43), ridge);
    ALBEDO = slate * (1.0 - 0.19 * course);
}
