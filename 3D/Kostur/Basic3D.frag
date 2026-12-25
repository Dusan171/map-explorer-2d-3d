#version 330 core
out vec4 FragColor;

in vec2 TexCoord;
in vec3 Normal;
in vec3 FragPos;

uniform sampler2D uTexture;
uniform vec3 lightPos;
uniform vec3 lightColor;
uniform vec4 objectColor;
uniform bool useTexture;

uniform vec3 pinLights[20];
uniform int pinCount;

void main() {
    float ambientStrength = 0.2;
    vec3 ambient = ambientStrength * lightColor;

    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * lightColor;

    vec3 redGlow = vec3(0.0);
    for(int i = 0; i < pinCount; i++) { 
        float dist = distance(FragPos, pinLights[i]);
        float attenuation = 1.0 / (1.0 + 0.01 * dist + 0.002 * (dist * dist));
        redGlow += vec3(1.0, 0.0, 0.0) * attenuation * 5.0; 
    } 

    vec4 tex = texture(uTexture, TexCoord);
    vec3 baseColor;
    
    if(useTexture) {
        if(tex.rgb == vec3(0.0)) baseColor = vec3(0.6); 
        else baseColor = tex.rgb;
    } else {
        baseColor = objectColor.rgb;
    }

    vec3 finalLight = ambient + diffuse + redGlow;
    FragColor = vec4(finalLight * baseColor, 1.0);
}