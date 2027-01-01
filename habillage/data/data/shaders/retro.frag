#version 110
// A mirror: a part of the picture of what is behind, see SDCarCamMirror. That picture is taken looking back,
// so the left of the car is on its right; a real mirror shows the left on the left.
uniform sampler2D diffusemap;   // the image of the model, where the mirror is not in use
uniform sampler2D arriere;
uniform vec2 champ;             // tangents of the half angles of that picture
uniform vec4 miroir;            // yaw towards the left, pitch upwards, width seen (radians), height / width
uniform float actif;

//@courbe

void main()
{
    vec2 uv = gl_TexCoord[0].xy;

#ifndef ECRAN
    if (actif < 0.5)
    {
        vec3 jour = gl_LightSource[0].ambient.rgb + gl_LightSource[1].ambient.rgb + 0.5 * gl_LightSource[1].diffuse.rgb;
        gl_FragColor = vec4(texture2D(diffusemap, uv).rgb * min(jour, 1.0), 1.0);
        return;
    }
#endif

    float a = miroir.x + (0.5 - uv.x) * miroir.z, b = miroir.y + (uv.y - 0.5) * miroir.z * miroir.w;
    vec2 p = vec2(tan(a), tan(b) / cos(a)) / champ;
    // Glass and silver keep nine tenths of the light
    vec3 c = max(texture2D(arriere, clamp(p * 0.5 + 0.5, 0.002, 0.998)).rgb, 0.0) * 0.9;

#ifdef COURBE
    // Over the picture, once it is finished
    c = courbe(pow(min(c, vec3(2.5)), vec3(2.2)));
#endif
    gl_FragColor = vec4(c, 1.0);
}
