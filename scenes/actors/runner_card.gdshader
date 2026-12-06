shader_type spatial;
render_mode cull_disabled, specular_disabled;

uniform sampler2D portraits : source_color, filter_nearest, repeat_disable;
varying flat float portrait;
varying flat float mirrored;

void vertex()
{
    vec3 up = vec3(0.0, 1.0, 0.0);
    vec3 toward_camera = normalize(vec3(MAIN_CAM_INV_VIEW_MATRIX[3].x - MODEL_MATRIX[3].x, 0.0,
        MAIN_CAM_INV_VIEW_MATRIX[3].z - MODEL_MATRIX[3].z));
    float facing = dot(-MODEL_MATRIX[2].xyz, toward_camera);
    portrait = facing > 0.58 ? 2.0 : (facing < -0.58 ? 0.0 : 1.0);
    mirrored = portrait == 1.0 && dot(MODEL_MATRIX[0].xyz, toward_camera) < 0.0 ? 1.0 : 0.0;
    mat4 card = mat4(vec4(cross(up, toward_camera), 0.0), vec4(up, 0.0),
        vec4(toward_camera, 0.0), MODEL_MATRIX[3]);
    MODELVIEW_MATRIX = VIEW_MATRIX * card;
    MODELVIEW_NORMAL_MATRIX = mat3(MODELVIEW_MATRIX);
}

void fragment()
{
    float x = mix(UV.x, 1.0 - UV.x, mirrored);
    vec4 texel = texture(portraits, vec2((portrait + clamp(x, 0.001, 0.999)) / 3.0, UV.y));
    ALBEDO = texel.rgb;
    NORMAL = normalize(NORMAL * 0.5 + (VIEW_MATRIX * vec4(0.0, 1.0, 0.0, 0.0)).xyz);
    ROUGHNESS = 1.0;
    ALPHA = texel.a;
    ALPHA_SCISSOR_THRESHOLD = 0.5;
}
