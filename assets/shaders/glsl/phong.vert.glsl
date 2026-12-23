layout(location = 0) in vec3 a_vertexPosition;
layout(location = 1) in vec3 a_vertexNormal;

out vec3 v_worldPosition;
out vec3 v_worldNormal;

void main()
{
    gl_Position = convertToScreenPosition(a_vertexPosition);
    v_worldPosition = convertToWorldPosition(a_vertexPosition);
    v_worldNormal = convertToWorldNormal(a_vertexNormal);
}
