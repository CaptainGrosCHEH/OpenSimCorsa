#version 110

// car.frag, for the materials that come with a relief (normal map) or a gloss image.
// The light, the reflections and the fog are the same: without these images, same result.

varying vec3 normal;
varying vec3 pos;

uniform sampler2D diffusemap;
uniform sampler2D reliefmap;
uniform sampler2D glossmap;
uniform float relief;   // 0: no image
uniform float gloss;    // 0: no image
uniform sampler2D nightmap;
uniform float nuit;     // 0: no image
uniform float cadrans;  // 1: the lights are on

uniform vec4 specularColor;
uniform float smoothness;
uniform vec3 lightvector;
uniform vec4 lightpower;
uniform float astre;     // how bright the sun looks in the varnish: 1, and almost nothing for the moon
uniform vec4 ambientColor;

uniform int reflectionMappingMethod;
uniform samplerCube reflectionMapCube;
#ifdef METAL
uniform float paillettes;
#endif

//@ombres
//@phares
uniform vec3 lueurMats;  // lux of the lamps of the track where the car is

vec3 fog_Func(vec3 color)
{
    const float LOG2 = 1.442695;
    float fogCoord = gl_ProjectionMatrix[3].z/(gl_FragCoord.z * -2.0 + 1.0 - gl_ProjectionMatrix[2].z);
    float fogFactor = exp2(-gl_Fog.density * gl_Fog.density * fogCoord * fogCoord * LOG2);

    if (gl_Fog.density == 1.0)
        fogFactor = 1.0;

    return mix(gl_Fog.color.rgb, color, fogFactor);
}

// The models have no tangents: they come from how the image lies on the screen.
vec3 bumped(vec3 n, vec2 uv)
{
    vec3 dp1 = dFdx(pos), dp2 = dFdy(pos);
    vec2 du1 = dFdx(uv), du2 = dFdy(uv);
    vec3 a = cross(dp2, n), b = cross(n, dp1);
    vec3 t = a * du1.x + b * du2.x;
    vec3 s = a * du1.y + b * du2.y;
    float size = max(dot(t, t), dot(s, s));
    vec3 m = texture2D(reliefmap, uv).xyz * 2.0 - 1.0;

    if (size < 1e-20)
        return n;

    size = inversesqrt(size);
    return normalize(t * size * m.x + s * size * m.y + n * max(m.z, 0.1));
}

//@propre

void main()
{
    vec2 uv = vec2(gl_TexCoord[0]);
    vec3 n = normalize(normal);

    vec3 flat_n = n;

    if (relief > 0.0)
        n = bumped(n, uv);

    vec3 v = normalize(-pos);
    vec3 l = normalize(lightvector);
    vec3 h = normalize(l + v);

    float cosTh = max(0.0, dot(n, h));
    float cosTi = max(0.0, dot(n, l));
    vec4 diffuse = texture2D(diffusemap, uv);
    vec4 shine;
    float mirror = 0.30;

    if (gloss > 0.0)
    {
        // Black: matt. Middle grey: satin. White: as bright as the varnish of the body.
        float g = texture2D(glossmap, uv).r;

        shine = vec4(exp2(mix(-6.0, 8.0, g)) * pow(cosTh, exp2(mix(2.5, 8.2, g))));
        mirror *= g * g;
    }
    else
        shine = smoothness * specularColor * pow(cosTh, smoothness);

    // In the shade too, a grain has a lit side and a dark one
    float shade = 1.0 + 0.6 * dot(n - flat_n, l);
    vec4 color = vec4(ambientColor.rgb * shade, ambientColor.a) * diffuse + (diffuse + shine * astre) * lightpower * cosTi * ombre(pos, 0.00006);
#ifdef LUMINEUX
    {
        vec3 sun = lightpower.rgb * cosTi * ombre(pos, 0.00006);
        color.rgb = min(ambientColor.rgb * shade * diffuse.rgb + diffuse.rgb * sun, vec3(0.95)) + min(shine.rgb * sun * astre, vec3(1.5));
    }
#endif

#ifdef METAL
    if (gloss <= 0.0 && smoothness > 100.0)
    {
        float facing = clamp(dot(n, v), 0.0, 1.0);

        if (paillettes > 0.5)
            color.rgb += diffuse.rgb * lightpower.rgb * cosTi * ombre(pos, 0.00006) * (0.55 * pow(cosTh, 14.0) + 0.35 * pow(cosTh, 60.0));
        mirror = 0.04 + 0.76 * pow(1.0 - facing, 5.0);
    }
#endif
    if (nbPhares > 0 || matsAllumes > 0.0)
        color.rgb += diffuse.rgb * phares(pos, n, 0.03, lueurMats);

    if (reflectionMappingMethod != 0)
        color = mix(color, vec4(vec3(textureCube(reflectionMapCube, reflect(v, n))), 1.0), mirror);

    // Dials: their own light, on with the headlights
    if (nuit > 0.5)
        color.rgb += texture2D(nightmap, uv).rgb * cadrans;

    gl_FragColor = vec4(propre(fog_Func(color.rgb)), color.a);
}
