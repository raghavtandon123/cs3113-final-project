#version 330

uniform sampler2D texture0;
uniform vec4      colDiffuse;

uniform vec2  lightPosition;
uniform float lanternRadius;
uniform float hitFlash;

in vec2 fragTexCoord;
in vec2 fragPosition;
in vec4 fragColor;

out vec4 finalColor;

const float DARKNESS      = 0.32;
const vec3  LANTERN_TINT  = vec3(1.08, 1.0, 0.86);
const vec3  DANGER_RED    = vec3(1.0, 0.12, 0.10);

void main()
{
    vec4  colour   = texture(texture0, fragTexCoord) * colDiffuse * fragColor;
    float distance = distance(lightPosition, fragPosition);
    vec3  lit;

    if (distance < lanternRadius)
    {
        // inside the lantern's glow: full brightness, warm tint
        lit = colour.rgb * LANTERN_TINT;
    }
    else if (distance < lanternRadius * 2.0)
    {
        // the edge of the light: fade smoothly into the dark
        float t = (distance - lanternRadius) / lanternRadius;
        lit = colour.rgb * mix(1.0, DARKNESS, t);
    }
    else
    {
        // far away: dim, but numbers are still readable
        lit = colour.rgb * DARKNESS;
    }

    if (hitFlash > 0.0)
    {
        lit = mix(lit, DANGER_RED, hitFlash * 0.55);
    }

    finalColor = vec4(lit, colour.a);
}
