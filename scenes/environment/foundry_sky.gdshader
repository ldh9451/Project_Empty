shader_type sky;

uniform vec4 zenith : source_color = vec4(0.055, 0.087, 0.19, 1.0);
uniform vec4 horizon : source_color = vec4(0.38, 0.42, 0.53, 1.0);
uniform vec4 far_ridge : source_color = vec4(0.23, 0.26, 0.37, 1.0);
uniform vec4 near_ridge : source_color = vec4(0.14, 0.18, 0.27, 1.0);

float skyline(float azimuth, float count, float seed)
{
    float a = azimuth * TAU;
    return 0.05 + 0.025 * sin(a * 4.0 + seed) + 0.026 * sin(a * 9.0 - seed)
        + 0.014 * cos(a * count + seed) + 0.007 * sin(a * 21.0);
}

void sky()
{
    float azimuth = atan(EYEDIR.x, EYEDIR.z) / TAU + 0.5;
    float y = EYEDIR.y;
    vec3 atmosphere = mix(horizon.rgb, zenith.rgb, smoothstep(-0.06, 0.55, y));
    float moon = distance(EYEDIR, normalize(vec3(-0.42, 0.26, -1.0)));
    atmosphere += vec3(0.65, 0.56, 0.38) * (1.0 - smoothstep(0.030, 0.033, moon));
    atmosphere = mix(atmosphere, far_ridge.rgb, 1.0 - smoothstep(-0.003, 0.003, y - skyline(azimuth, 46.0, 3.9)));
    atmosphere = mix(atmosphere, near_ridge.rgb, 1.0 - smoothstep(-0.002, 0.002, y - skyline(azimuth, 29.0, 1.7) * 0.68 + 0.045));
    COLOR = atmosphere;
}
