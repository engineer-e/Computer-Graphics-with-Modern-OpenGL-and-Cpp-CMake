#version 330 core
in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

uniform vec3 lightPos;
uniform vec3 viewPos;
uniform vec3 lightColor;

uniform sampler2D baseColorMap;
uniform sampler2D normalMap;

out vec4 FragColor;

void main(){
    vec3 normal = texture(normalMap, TexCoord).rgb;
    normal = normalize(normal*2.0 - 1.0); // convert [0,1] to [-1,1]

    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(normal, lightDir), 0.0);
    
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);

    vec3 color = texture(baseColorMap, TexCoord).rgb;
    vec3 result = (0.2 + diff + 0.5*spec) * color * lightColor;

    FragColor = vec4(result,1.0);
}