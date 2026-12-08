uniform vec4 shadow_tint : source_color = vec4(0.39, 0.51, 0.79, 1.0);

void light()
{
    float facing = dot(NORMAL, LIGHT);
    if (LIGHT_IS_DIRECTIONAL)
    {
        float visibility = smoothstep(0.36, 0.53, ATTENUATION);
        float middle = smoothstep(0.18, 0.21, facing) * visibility;
        float highlight = smoothstep(0.49, 0.52, facing) * visibility;
        vec3 shade = mix(shadow_tint.rgb, mix(shadow_tint.rgb, vec3(1.0), 0.48), middle);
        shade = mix(shade, vec3(1.0), highlight);
        DIFFUSE_LIGHT += shade * LIGHT_COLOR / PI;
    }
    else
    {
        DIFFUSE_LIGHT += max(facing, 0.0) * LIGHT_COLOR * ATTENUATION / PI;
    }
}
