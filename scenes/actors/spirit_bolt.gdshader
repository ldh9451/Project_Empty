shader_type spatial;
render_mode unshaded;

instance uniform float frost = 0.0;
varying float tail;

void vertex()
{
    tail = smoothstep(0.0, 0.5, VERTEX.z);
    VERTEX.xy *= 1.0 - 0.7 * tail;
    VERTEX.x += sin(TIME * 15.0 + tail * 4.0) * 0.11 * tail;
    VERTEX.z += 0.95 * tail;
}

void fragment()
{
    float rim = clamp(dot(normalize(NORMAL), normalize(VIEW)), 0.0, 1.0);
    vec3 aura = mix(vec3(0.96, 0.13, 0.018), vec3(0.11, 0.24, 1.0), frost);
    ALBEDO = mix(aura, vec3(1.0, 0.92, 0.76), smoothstep(0.56, 0.83, rim) * (1.0 - tail));
    EMISSION = aura * 0.32;
}
