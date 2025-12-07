#version 330 core
out vec4 FragColor;

uniform sampler2D text;
uniform vec3 textColor;

void main()
{
    float alpha = texture(text, gl_PointCoord).r;
    FragColor = vec4(textColor, alpha);
}