shader_type spatial;
render_mode cull_disabled, specular_disabled;
varying vec2 roof_uv;

void vertex()
{
    vec2 p = VERTEX.xz;
    roof_uv = p;
    vec2 edge = abs(p) / vec2(7.0, 2.8);
    float slope = clamp(min(1.0 - edge.y, (1.0 - edge.x) * 2.4), 0.0, 1.0);
    VERTEX.y += 1.75 * slope * slope + 0.68 * pow(edge.x, 4.0) * (0.4 + edge.y);
}

void fragment()
{
    float ridge = pow(0.5 + 0.5 * cos(roof_uv.x * 26.0), 4.0);
    float course = step(0.91, fract(abs(roof_uv.y) * 4.0));
    ALBEDO = mix(vec3(0.029, 0.044, 0.082), vec3(0.13, 0.21, 0.29), 0.76 * ridge + 0.22 * course);
    ROUGHNESS = 0.76;
}
