#version 330 core

#define MAX_LIGHTS 16

layout(location = 0) out vec4 fragmentColor;

in vec4 normal;
in vec3 fragPos;
in vec3 worldPos;
in vec2 tCoord;

uniform int numLights;
uniform vec4 lightPosWorld[MAX_LIGHTS];
uniform vec3 lightIntensity[MAX_LIGHTS];

uniform mat4 viewMatrix;

uniform sampler2D textureUnit;
uniform sampler2DArray shadowMaps;
uniform mat4 lightSpaceMatrices[MAX_LIGHTS];
uniform bool receiveShadows;
uniform bool useTexture;
uniform float textureScale;

uniform vec3 Ia;
uniform vec3 ka, kd, ks;
uniform float phongExp;

// Each light samples its own layer of the depth texture array.
float calculateShadow(int i, float nDotLight)
{
    if (!receiveShadows) return 0.0;
    vec4 clip = lightSpaceMatrices[i] * vec4(worldPos, 1.0);
    if (clip.w <= 0.0) return 0.0;
    vec3 projCoords = clip.xyz / clip.w * 0.5 + 0.5;
    if (any(lessThan(projCoords, vec3(0.0))) ||
        any(greaterThan(projCoords, vec3(1.0)))) return 0.0;
    float closestDepth = texture(shadowMaps, vec3(projCoords.xy, float(i))).r;
    // float bias = max(0.00015 * (1.0 - nDotLight), 0.00002);
    float bias = max(0.001 * (1.0 - nDotLight), 0.0002);
    return projCoords.z - bias > closestDepth ? 1.0 : 0.0;
}

void main(void)
{
    vec3 surfaceNormal = normalize(normal.xyz);

    // Viewing direction in camera space
    vec3 v = normalize(-fragPos);

    // Retrieve texture color if available
    vec3 texel = vec3(1.0);

    if (useTexture)
    {
        texel = texture(textureUnit,
                        tCoord * textureScale).rgb;
    }

    // Ambient contribution (only calculated once)
    vec3 color = ka * Ia * texel;

    // Calculate contribution from each light
    for (int i = 0; i < numLights; i++)
    {
        // Transform light into camera space
        vec4 lightPos = viewMatrix * lightPosWorld[i];

        // Direction from fragment to light
        // vec3 l = normalize(lightPos.xyz - fragPos);
        vec3 lightVector = lightPos.xyz - fragPos;

        float distance = length(lightVector);

        vec3 l = normalize(lightVector);

        float attenuation = 1.0 /
            (1.0 + 0.01 * distance
                + 0.0001 * distance * distance);


        float nDotLight = dot(surfaceNormal, l);

        if (nDotLight > 0.0)
        {
            // Diffuse contribution
            vec3 diffuse = kd * texel * nDotLight;

            vec3 specular = vec3(0.0);

            // Halfway vector
            vec3 halfway = v + l;

            if (length(halfway) > 1e-8)
            {
                vec3 h = normalize(halfway);

                float nDotH = max(
                    0.0, dot(surfaceNormal, h)
                );

                // Specular contribution
                specular = ks * pow(nDotH, phongExp);
            }

            // Add this light's contribution
            // color += (diffuse + specular) * lightIntensity[i];
            float shadow = calculateShadow(i, nDotLight);
            color += (1.0 - shadow) * (diffuse + specular) * lightIntensity[i] * attenuation;
        }
    }

    fragmentColor = vec4(color, 1.0);
}

