out vec2 v_uv;

// To spare the cost of transfering vertices and indices for a textured quad through the bus,
// a clipped triangle is used as the target geometry to draw the render texture onto.
//
// (-1, 3)
//   *
//   | \
//   |  \
//   |   \
//   |    \
// (-1, 1)-(1, 1)
//   |      | \
//   |      |  \
//   |      |   \
// (-1,-1)-(1,-1) * (3, -1)

void main()
{
    // vertexID 0 uv -> (0, 0)
    // vertexID 1 uv -> (2, 0)
    // vertexDI 2 uv -> (0, 2)
    v_uv = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);

    // vertexID 0 position -> (0*2 - 1, 0*2 - 1) = (-1, -1)
    // vertexID 1 position -> (2*2 - 1, 0*2 - 1) = ( 3, -1)
    // vertexID 2 position -> (0*2 - 1, 2*2 - 1) = (-1,  3)
    gl_Position = vec4(v_uv * vec2(2.0, 2.0) + vec2(-1.0, -1.0), 0.0, 1.0);
}
