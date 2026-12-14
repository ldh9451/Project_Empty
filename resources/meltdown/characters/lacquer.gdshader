shader_type spatial;
render_mode cull_disabled, ambient_light_disabled, specular_disabled;

// The models store linear albedo in vertex colors. UV.x selects brass,
// UV.y distinguishes luminous enamel from cloth and forged metal.
uniform float flash : hint_range(0.0, 1.0) = 0.0;
uniform float radiance = 1.0;
uniform vec4 spirit : source_color = vec4(0.3, 1.0, 0.94, 1.0);
uniform float awaken = 0.0;
uniform float burn_height = -2.0;
varying vec3 world_position;

void vertex()
{
    world_position = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
}

void fragment()
{
    float metal = UV.x;
    float fire = 1.0 - UV.y;
    // Forward+ linearizes the color attribute. Preserve the GLB's authored linear palette.
    vec3 base = mix(12.92 * COLOR.rgb, 1.055 * pow(COLOR.rgb, vec3(1.0 / 2.4)) - 0.055,
        greaterThan(COLOR.rgb, vec3(0.0031308)));
    if (OUTPUT_IS_SRGB) {
        base = COLOR.rgb;
    }
    base = mix(COLOR.rgb, base, 0.78);
    vec3 n = normalize(NORMAL);
    float rim = 1.0 - abs(dot(n, VIEW));
    float glint = smoothstep(0.69, 0.79, dot(n, normalize(vec3(-0.32, 0.64, 0.69))));
    float edge = smoothstep(0.58, 0.83, rim);
    float cold = fire * step(base.r + 0.2, base.b);
    base = mix(base, spirit.rgb, cold * 0.82);
    base = mix(base, vec3(1.0, 0.18, 0.025), awaken * metal * 0.34);
    ALBEDO = base;
    EMISSION = base * (0.045 + edge * 0.26 + radiance * fire * 0.82);
    EMISSION += metal * (glint * 0.31 + edge * 0.24) * vec3(1.0, 0.81, 0.39);
    EMISSION += flash * vec3(1.0, 0.77, 0.53);
    if (burn_height > -1.0) {
        float edge_y = world_position.y + 0.08 * sin(world_position.x * 19.0 + world_position.z * 16.0)
            + 0.05 * sin(world_position.z * 29.0 - world_position.x * 35.0);
        if (edge_y < burn_height) {
            discard;
        }
        EMISSION += vec3(3.0, 1.2, 0.13) * (1.0 - smoothstep(0.0, 0.19, edge_y - burn_height));
    }
}

void light()
{
    float facing = dot(NORMAL, LIGHT);
    float band = smoothstep(-0.12, -0.065, facing) * 0.36 + smoothstep(0.42, 0.48, facing) * 0.64;
    vec3 shade = mix(vec3(0.47, 0.55, 0.79), vec3(1.0), band * smoothstep(0.19, 0.75, ATTENUATION));
    DIFFUSE_LIGHT += ALBEDO * shade * LIGHT_COLOR / PI;
}
