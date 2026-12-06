shader_type spatial;
render_mode unshaded, fog_disabled, cull_disabled, depth_draw_never, depth_test_disabled;

uniform sampler2D scene_color : hint_screen_texture, repeat_disable, filter_nearest;
uniform sampler2D scene_depth : hint_depth_texture, repeat_disable, filter_nearest;
uniform vec4 ink_color : source_color = vec4(0.13, 0.065, 0.18, 1.0);
uniform float width_pixels : hint_range(0.0, 3.0) = 1.0;
uniform float depth_threshold = 0.16;
uniform float pixel_height : hint_range(240.0, 800.0) = 400.0;
uniform vec4 haze_color : source_color = vec4(0.48, 0.37, 0.49, 1.0);

void vertex()
{
    // Reverse-Z near plane; this pass draws before translucent combat effects.
    POSITION = vec4(VERTEX.xy, 1.0, 1.0);
}

float view_depth(vec2 uv, mat4 inverse_projection)
{
    float depth = texture(scene_depth, uv).r;
    vec4 position = inverse_projection * vec4(uv * 2.0 - 1.0, depth, 1.0);
    return -position.z / position.w;
}

void fragment()
{
    float pixel = max(1.0, round(VIEWPORT_SIZE.y / pixel_height));
    vec2 uv = (floor(SCREEN_UV * VIEWPORT_SIZE / pixel) + 0.5) * pixel / VIEWPORT_SIZE;
    vec2 step_uv = pixel * width_pixels / VIEWPORT_SIZE;
    float depth = view_depth(uv, INV_PROJECTION_MATRIX);
    float neighbor = max(max(view_depth(uv + vec2(step_uv.x, 0.0), INV_PROJECTION_MATRIX),
        view_depth(uv - vec2(step_uv.x, 0.0), INV_PROJECTION_MATRIX)),
        max(view_depth(uv + vec2(0.0, step_uv.y), INV_PROJECTION_MATRIX),
        view_depth(uv - vec2(0.0, step_uv.y), INV_PROJECTION_MATRIX)));
    float edge = smoothstep(depth_threshold, depth_threshold * 1.5, neighbor - depth);
    vec3 color = mix(texture(scene_color, uv).rgb, ink_color.rgb, edge * 0.72);
    float haze = smoothstep(11.0, 42.0, depth) * step(0.00001, texture(scene_depth, uv).r);
    ALBEDO = mix(color, haze_color.rgb, haze * 0.45);
    ALPHA = 1.0;
}
