#version 430

layout (rgba32f, binding = 0) uniform image2D outputImage;
layout (local_size_x = 16, local_size_y = 16) in;

void main() {
    ivec2 pixelCoords = ivec2(gl_GlobalInvocationID.xy);
    vec4 color = vec4(
        float(pixelCoords.x) / 800.0,
        float(pixelCoords.y) / 600.0,
        0.2,
        1.0
    );
    imageStore(outputImage, pixelCoords, color);
}