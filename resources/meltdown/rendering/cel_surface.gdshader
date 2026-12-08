shader_type spatial;
render_mode ambient_light_disabled, specular_disabled;

uniform vec4 base_color : source_color = vec4(1.0);

#include "res://resources/meltdown/rendering/cel_light.gdshaderinc"

void fragment()
{
    ALBEDO = base_color.rgb;
}
