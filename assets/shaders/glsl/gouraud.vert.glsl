layout(location = 0) in vec3 a_vertexPosition;
layout(location = 1) in vec3 a_vertexNormal;

out vec3 v_rgb;

void main()
{
    gl_Position = convertToScreenPosition(a_vertexPosition);
    vec3 worldPosition = convertToWorldPosition(a_vertexPosition);
    vec3 worldNormal = convertToWorldNormal(a_vertexNormal);

    v_rgb = classicADSLightModel(worldPosition, worldNormal);
}
