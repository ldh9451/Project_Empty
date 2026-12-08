shader_type sky;

uniform vec4 zenith : source_color = vec4(0.25, 0.57, 0.87, 1.0);
uniform vec4 horizon : source_color = vec4(0.72, 0.90, 0.96, 1.0);
uniform vec4 far_ridge : source_color = vec4(0.51, 0.71, 0.87, 1.0);
uniform vec4 near_ridge : source_color = vec4(0.32, 0.57, 0.74, 1.0);

float skyline(float azimuth, float count, float seed)
{
    float a = azimuth * TAU;
    return 0.05 + 0.025 * sin(a * 4.0 + seed) + 0.026 * sin(a * 9.0 - seed)
        + 0.014 * cos(a * count + seed) + 0.007 * sin(a * 21.0);
}

float cloud_shape(vec2 p)
{
    float bank = length((p + vec2(0.0, 0.009)) / vec2(0.050, 0.019));
    float crest = length((p - vec2(0.004, 0.013)) / vec2(0.023, 0.030));
    float tip = length((p - vec2(0.034, 0.003)) / vec2(0.029, 0.022));
    return 1.0 - smoothstep(0.95, 1.01, min(bank, min(crest, tip)));
}

void sky()
{
    float azimuth = atan(EYEDIR.x, EYEDIR.z) / TAU + 0.5;
    float y = EYEDIR.y;
    vec3 atmosphere = mix(horizon.rgb, zenith.rgb, smoothstep(-0.035, 0.32, y));
    vec2 cloud_uv = vec2(fract(azimuth * 5.0) - 0.47, y - 0.125 - 0.04 * sin(floor(azimuth * 5.0) * 3.5));
    cloud_uv.x *= 0.48;
    vec3 cloud_color = mix(vec3(0.70, 0.77, 0.96), vec3(1.0, 0.96, 0.84), smoothstep(-0.008, 0.004, cloud_uv.y));
    atmosphere = mix(atmosphere, cloud_color, cloud_shape(cloud_uv));
    atmosphere = mix(atmosphere, far_ridge.rgb, 1.0 - smoothstep(-0.003, 0.003, y - skyline(azimuth, 46.0, 3.9)));
    atmosphere = mix(atmosphere, near_ridge.rgb, 1.0 - smoothstep(-0.002, 0.002, y - skyline(azimuth, 29.0, 1.7) * 0.68 + 0.045));
    COLOR = atmosphere;
}
