in vec2 v_uv;

uniform sampler2D u_texture;

layout(location = 0) out vec4 o_fragColor;

void main()
{
    vec4 linearRGB = texture(u_texture, v_uv);
    // Apply inverse of monitor's 2.2 power curve
    float gamma = 2.2;
    vec3 sRGB = pow(linearRGB.rgb, vec3(1.0/gamma));
    o_fragColor = vec4(sRGB, 1.0);
}
