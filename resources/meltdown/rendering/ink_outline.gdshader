shader_type spatial;
render_mode unshaded, fog_disabled, cull_disabled, depth_draw_never, depth_test_disabled;

uniform sampler2D scene_color : hint_screen_texture, repeat_disable, filter_nearest;
uniform sampler2D scene_depth : hint_depth_texture, repeat_disable, filter_nearest;
#if CURRENT_RENDERER == RENDERER_FORWARD_PLUS
uniform sampler2D scene_normals : hint_normal_roughness_texture, repeat_disable, filter_nearest;
#endif
uniform vec4 ink_color : source_color = vec4(0.13, 0.065, 0.18, 1.0);
uniform float width_pixels : hint_range(0.0, 3.0) = 1.0;
uniform float depth_threshold = 0.16;
uniform float pixel_height : hint_range(0.0, 2160.0) = 400.0;
uniform vec4 haze_color : source_color = vec4(0.48, 0.37, 0.49, 1.0);
uniform float haze_strength : hint_range(0.0, 1.0) = 0.45;

void vertex()
{
    // Reverse-Z near plane; this pass draws before translucent combat effects.
    POSITION = vec4(VERTEX.xy, 1.0, 1.0);
}

float view_depth(vec2 uv, mat4 inverse_projection)
{
    float depth = texture(scene_depth, uv).r;
#if CURRENT_RENDERER == RENDERER_COMPATIBILITY
    depth = depth * 2.0 - 1.0;
#endif
    vec4 position = inverse_projection * vec4(uv * 2.0 - 1.0, depth, 1.0);
    return -position.z / position.w;
}

#if CURRENT_RENDERER == RENDERER_FORWARD_PLUS
float normal_difference(vec2 uv, vec3 center)
{
    vec3 delta = texture(scene_normals, uv).xyz - center;
    return dot(delta, delta);
}
#endif

void fragment()
{
    float pixel = pixel_height > 0.0 ? max(1.0, round(VIEWPORT_SIZE.y / pixel_height)) : 1.0;
    vec2 uv = (floor(SCREEN_UV * VIEWPORT_SIZE / pixel) + 0.5) * pixel / VIEWPORT_SIZE;
    vec2 step_uv = pixel * width_pixels / VIEWPORT_SIZE;
    vec2 dx = vec2(step_uv.x, 0.0);
    vec2 dy = vec2(0.0, step_uv.y);
    float depth = view_depth(uv, INV_PROJECTION_MATRIX);
    float neighbor = max(max(view_depth(uv + dx, INV_PROJECTION_MATRIX), view_depth(uv - dx, INV_PROJECTION_MATRIX)),
        max(view_depth(uv + dy, INV_PROJECTION_MATRIX), view_depth(uv - dy, INV_PROJECTION_MATRIX)));
    float threshold = max(depth_threshold, depth * 0.018);
    float edge = smoothstep(threshold, threshold * 1.5, neighbor - depth) * 0.84;
    float surface = step(0.00001, texture(scene_depth, uv).r);
#if CURRENT_RENDERER == RENDERER_FORWARD_PLUS
    vec3 normal = texture(scene_normals, uv).xyz;
    float difference = max(max(normal_difference(uv + dx, normal), normal_difference(uv - dx, normal)),
        max(normal_difference(uv + dy, normal), normal_difference(uv - dy, normal)));
    float crease = smoothstep(0.16, 0.34, difference) * 0.54;
    edge = max(edge, crease);
#endif
    vec3 color = mix(texture(scene_color, uv).rgb, ink_color.rgb, edge * surface);
    float haze = smoothstep(11.0, 42.0, depth) * surface;
    ALBEDO = mix(color, haze_color.rgb, haze * haze_strength);
    ALPHA = 1.0;
}
