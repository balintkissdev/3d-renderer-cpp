// Avoid transferring buffers by drawing the cubemap texture into a
// screen-space triangle instead.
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
//
// Sources:
// - OpenGL SuperBible 7th Edition, page 594
// - https://webgpufundamentals.org/webgpu/lessons/webgpu-skybox.html
// - https://wallisc.github.io/rendering/2021/04/18/Fullscreen-Pass.html

uniform mat4 u_inverseViewProjection;

out vec3 v_str;

void main()
{
    // Procedural triangle generation.
    // vertexID 0 position -> (0*2 - 1, 0*2 - 1) = (-1, -1)
    // vertexID 1 position -> (2*2 - 1, 0*2 - 1) = ( 3, -1)
    // vertexID 2 position -> (0*2 - 1, 2*2 - 1) = (-1,  3)
    vec2 screenTrianglePos =
        vec2(gl_VertexID << 1 & 2, gl_VertexID & 2) * vec2(2.0, 2.0) + vec2(-1.0, -1.0);
    vec4 pos = vec4(screenTrianglePos, 1.0, 1.0);
    gl_Position = pos;
    vec4 cubemapLookDir = u_inverseViewProjection * pos;
    // Convert 4D to 3D
    v_str = cubemapLookDir.xyz / cubemapLookDir.w;
}
