#version 330 core
out vec4 FragColor;

in vec2 TexCoord;

uniform sampler2D uTexture;
uniform vec4 uColor;
uniform bool useTexture;

void main()
{
    if (useTexture) {
        vec4 texColor = texture(uTexture, TexCoord);
        if(texColor.a < 0.1)
            discard;
        FragColor = texColor * uColor;
    } else {
        FragColor = uColor;
    }
}