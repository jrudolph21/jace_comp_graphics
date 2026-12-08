#version 330 core

layout(location = 0) out vec4 fragmentColor;

in vec4 normal;
in vec3 lightDir;
in vec3 halfV;
in vec4 fragPosLightSpace;

uniform vec3 lightIntensity;
uniform sampler2D shadowMap;

uniform vec3 Ia;
uniform vec3 ka, kd, ks;
uniform float phongExp;

float calculateShadow(vec4 fragPosLightSpace)
{
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;

    // Convert from NDC to texture space
    projCoords = projCoords * 0.5 + 0.5;

    float closestDepth = texture(shadowMap, projCoords.xy).x;

    float currentDepth = projCoords.z;

    float bias = 0.0005;

    float shadow = currentDepth - bias > closestDepth ? 1.0 : 0.0;

    return shadow;
}

void main(void)
{
    vec3 surfaceNormal = normalize(normal.xyz);
    vec3 l = normalize(lightDir);

    vec3 color = ka * Ia;

    float nDotLight = dot(surfaceNormal, l);


    if (nDotLight > 0.0)
    {
        // diffuse
        vec3 diffuse = kd * nDotLight;
        vec3 specular = vec3(0.0);

        // Halfway vector 
        vec3 halfway = halfV;

        if (length(halfway) > 1e-8)
        {
            vec3 h = normalize(halfway);

            // specular
            float nDotH = max(0.0, dot(surfaceNormal, h));
            specular = ks * pow(nDotH, phongExp);
        }

        float shadow = calculateShadow(fragPosLightSpace);

        color += (1.0- shadow) * (diffuse + specular) * lightIntensity;
    }

    fragmentColor = vec4(color, 1.0);

    
}