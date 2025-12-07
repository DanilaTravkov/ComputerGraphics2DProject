#version 330 core
out vec4 FragColor;

in vec2 TexCoord;
uniform sampler2D texture1;
uniform vec3 textColor = vec3(1.0, 1.0, 1.0);

void main() {
    vec4 texColor = texture(texture1, TexCoord);
    
    // Discard pixels with low alpha
    if (texColor.a < 0.1) {
        discard;
    }
    
    // Discard white/near-white pixels (removes white background)
    float brightness = (texColor.r + texColor.g + texColor.b) / 3.0;
    if (brightness > 0.95) {
  discard;
    }
    
    FragColor = vec4(textColor * texColor.rgb, texColor.a);
}