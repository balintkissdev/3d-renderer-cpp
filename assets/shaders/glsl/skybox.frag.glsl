in vec3 v_str;

uniform samplerCube u_skyboxTexture;

layout (location = 0) out vec4 o_fragColor;

void main()
{
    o_fragColor = texture(u_skyboxTexture, v_str);
}
