#version 110

// As in the original data, plus what the launcher can switch on, see SDEffects::carDefines():
// OMBRES (the shadow of the scenery falls on the cars), METAL (varnish, and metallic paint for the cars that declare one), LUMINEUX (final image).

varying vec3 normal;
varying vec3 pos;

uniform sampler2D diffusemap;
//uniform sampler2D shadowmap;

uniform vec4 specularColor;
uniform float smoothness;
uniform vec3 lightvector;
uniform vec4 lightpower;
uniform float astre;     // how bright the sun looks in the varnish: 1, and almost nothing for the moon
uniform vec4 ambientColor;

uniform int reflectionMappingMethod;
uniform samplerCube reflectionMapCube;
uniform sampler2D reflectionMap2DSampler;
uniform vec3 reflectionMapStaticOffsetCoords;
#ifdef METAL
uniform float paillettes;
#endif

//@ombres
//@phares
uniform vec3 lueurMats;  // lux of the lamps of the track where the car is

vec4 reflectionMappingContribution(vec3 reflectDirection)
{
     vec3 envcolor = vec3(textureCube(reflectionMapCube, reflectDirection));
     return vec4(envcolor, 1.0);
}

vec3 fog_Func(vec3 color)
{
	const float LOG2 = 1.442695;
	float fogCoord = gl_ProjectionMatrix[3].z/(gl_FragCoord.z * -2.0 + 1.0 - gl_ProjectionMatrix[2].z);
	float fogFactor = exp2(-gl_Fog.density * gl_Fog.density * fogCoord * fogCoord * LOG2);

	if(gl_Fog.density == 1.0)
		fogFactor=1.0;

	return mix(gl_Fog.color.rgb, color, fogFactor);
}

//@propre

void main()
{
    //vec3 delta_normal = texture2D(normalmap, vec2(gl_TexCoord[0]));
    //vec3 norma = normalize(normal+delta_normal);
    //vec3 s_worldspace = texture2D(shadowmap, vec2(gl_TexCoord[1]));
    vec3 norma = normal;
    vec3 v = normalize(-pos);
    vec3 l = normalize(lightvector);
    vec3 h = normalize(l+v);
    vec3 reflectDirection = reflect(v, normal);

    float cosTh = max(0.0, dot(norma, h));
    float cosTi = max(0.0, dot(norma, l));

    vec4 diffuse =  texture2D(diffusemap, vec2(gl_TexCoord[0]));
    //vec4 shadow =  texture2D(shadowemap, vec2(gl_TexCoord[1]));
    vec4 fcolor  =  ambientColor*diffuse+(diffuse+ smoothness*specularColor*pow(cosTh,smoothness))*lightpower*cosTi;
    vec4 final_color;
    float mirror = 0.30;

#if defined(OMBRES) || defined(METAL)
    vec3 sun = vec3(lightpower) * cosTi * ombre(pos, 0.00006);
    vec3 body = vec3(diffuse), shine = vec3(smoothness * specularColor * pow(cosTh, smoothness));
#ifdef METAL
    // Paint and varnish only: the dashboard and the dull parts have a low smoothness
    if (smoothness > 100.0)
    {
        vec3 nn = normalize(normal);
        float facing = clamp(dot(nn, v), 0.0, 1.0);
        float near_sun = max(0.0, dot(nn, h));

        // Varnish: what a layer of refraction index 1.5 sends back (Fresnel, by Schlick's formula), 4 % in
        // front and everything at a grazing angle. A little less there: the body is never that flat.
        mirror = 0.04 + 0.76 * pow(1.0 - facing, 5.0);
        // Flakes under it, only for the paints that have some: a wide sheen, darker on the sides
        if (paillettes > 0.5)
        {
            body *= mix(0.72, 1.10, facing);
            shine += body * (0.55 * pow(near_sun, 14.0) + 0.35 * pow(near_sun, 60.0));
        }
    }
#endif
    fcolor = vec4(vec3(ambientColor) * vec3(diffuse) + (body + shine * astre) * sun, ambientColor.a * diffuse.a + diffuse.a * lightpower.a * cosTi);
#endif
#ifdef LUMINEUX
    // Only the shine is brighter than white, not the paint
    {
#if !(defined(OMBRES) || defined(METAL))
        vec3 sun = vec3(lightpower) * cosTi, body = vec3(diffuse), shine = vec3(smoothness * specularColor * pow(cosTh, smoothness));
#endif
        fcolor.rgb = min(vec3(ambientColor) * vec3(diffuse) + body * sun, vec3(0.95)) + min(shine * sun * astre, vec3(1.5));
    }
#endif

    if (nbPhares > 0 || matsAllumes > 0.0)
        fcolor.rgb += vec3(diffuse) * phares(pos, normalize(normal), 0.03, lueurMats);

    if(reflectionMappingMethod!=0)
	{
        final_color = mix(reflectionMappingContribution(reflectDirection), fcolor , 1.0 - mirror);
    }else
	{
        final_color = fcolor;
    }

	vec3 colorfog = vec3(final_color[0], final_color[1], final_color[2]);
    final_color = vec4(fog_Func(colorfog), final_color[3]);

    //final_color = (diffuse * shadow);
    gl_FragColor  = vec4(propre(final_color.rgb), final_color.a);
}
