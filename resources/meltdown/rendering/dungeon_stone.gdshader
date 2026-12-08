shader_type spatial;
render_mode ambient_light_disabled, specular_disabled;

uniform vec4 tint : source_color = vec4(1.0);
uniform bool terrain_palette = true;
uniform vec4 floor_color : source_color = vec4(0.74, 0.75, 0.72, 1.0);
uniform vec4 warm_slab_color : source_color = vec4(0.83, 0.77, 0.66, 1.0);
uniform vec4 wall_color : source_color = vec4(0.27, 0.62, 0.64, 1.0);
uniform vec4 ink_color : source_color = vec4(0.19, 0.28, 0.45, 1.0);
uniform float texture_strength : hint_range(0.0, 1.0) = 0.065;
varying vec3 surface_position;
varying vec3 surface_normal;

#include "res://resources/meltdown/rendering/cel_light.gdshaderinc"

float hash(vec2 p)
{
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

void vertex()
{
    // Object coordinates keep falling-block marks attached to their surface.
    surface_position = VERTEX;
    surface_normal = NORMAL;
}

void fragment()
{
    bool floor_surface = terrain_palette && COLOR.r < 0.1;
    vec3 stone = tint.rgb;
    if (terrain_palette)
    {
        stone *= floor_surface ? floor_color.rgb : wall_color.rgb;
        if (COLOR.r > 0.9)
        {
            stone = vec3(1.0, 0.38, 0.025);
        }
        else if (COLOR.r > 0.5)
        {
            stone = mix(stone, vec3(0.48, 0.13, 0.045), 0.55);
        }
    }
    vec3 n = abs(surface_normal);
    vec2 p = n.y > 0.5 ? surface_position.xz : n.x > 0.5 ? surface_position.zy : surface_position.xy;
    if (terrain_palette && (COLOR.b > 0.8 || (COLOR.r > 0.24 && COLOR.r < 0.5)))
    {
        vec2 sigil = abs(fract(p) - 0.5);
        float border = 1.0 - smoothstep(0.012, 0.032, abs(max(sigil.x, sigil.y) - 0.42));
        float diamond = 1.0 - smoothstep(0.012, 0.036, abs(sigil.x + sigil.y - 0.25));
        stone = mix(stone, vec3(0.55, 0.33, 0.10), 0.78 * max(border, diamond));
        if (COLOR.b > 0.8)
        {
            EMISSION = vec3(0.7, 0.38, 0.09) * (diamond + border);
        }
    }
    vec2 cell = floor(p * 5.0);
    vec2 q = fract(p * 5.0);
    float seed = hash(cell);
    float scratch_distance = abs(q.y - 0.35 - sin(q.x * 3.8 + seed * 6.0) * 0.12);
    float antialias = max(fwidth(scratch_distance), 0.025);
    float scratch = (1.0 - smoothstep(0.025, 0.025 + antialias, scratch_distance));
    scratch *= step(0.78, seed) * smoothstep(0.05, 0.2, q.x) * (1.0 - smoothstep(0.7, 0.95, q.x));
    float patch = hash(floor(p * 1.7));
    if (floor_surface)
    {
        float row = floor(p.y);
        vec2 tile = vec2(p.x / 1.5 + mod(row, 2.0) * 0.5, p.y);
        float slab = hash(floor(tile));
        vec2 centered = abs(fract(tile + 0.5) - 0.5);
        vec2 antialias_joint = max(fwidth(p / vec2(1.5, 1.0)), vec2(0.001));
        vec2 seam = 1.0 - smoothstep(vec2(0.011), vec2(0.011) + antialias_joint, centered);
        vec2 readable = 1.0 - smoothstep(vec2(0.02), vec2(0.11), antialias_joint);
        float joint = max(seam.x * readable.x, seam.y * readable.y);
        stone *= mix(vec3(1.0), warm_slab_color.rgb / max(floor_color.rgb, vec3(0.001)), step(0.72, slab) * 0.68);
        stone *= 0.94 + slab * 0.1;
        stone = mix(stone, ink_color.rgb, joint * 0.23);
    }
    stone *= 0.94 + patch * 0.06;
    stone = mix(stone, ink_color.rgb, scratch * texture_strength);
    if (!floor_surface)
    {
        vec2 edge = min(UV, vec2(1.0) - UV);
        float joint = 1.0 - smoothstep(0.008, 0.022, min(edge.x, edge.y));
        stone = mix(stone, ink_color.rgb, joint * 0.65);
    }
    ALBEDO = stone;
}
