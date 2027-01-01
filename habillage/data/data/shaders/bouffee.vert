#version 110
// Smoke, dust, spray: squares that face the camera, see SDPuffs. gl_Vertex: centre of the puff;
// gl_MultiTexCoord1: where this corner is from there, in metres, the car that threw it, and how high the centre is. Lit by the headlights around.
varying vec4 teinte;
varying float loin;
uniform float voitureVue;   // the car of the camera
uniform float vueMiroir;       // 1: this is a picture of its mirrors
varying float sien;         // 1: thrown by this car, seen in its own mirrors
uniform float lueur;    // 1: gives its own light (sparks)

uniform float dansVoiture;
uniform float embruns;      // 1: water
varying float haut;         // m, above the track

//@phares

void main()
{
    vec4 p = gl_ModelViewMatrix * gl_Vertex;

    // Drops in the air only show the light of the sky: the colour of the mist, never brighter
    teinte = vec4(mix(gl_Color.rgb, gl_Fog.color.rgb * gl_Color.r, embruns), gl_Color.a);
    vec3 propre = teinte.rgb;
    if (nbPhares > 0 && lueur < 0.5)
        teinte.rgb += propre * 1.6 * phares(p.xyz, normalize(-p.xyz), 0.7, vec3(0.0));
    p.xy += gl_MultiTexCoord1.xy;
    sien = vueMiroir * (1.0 - step(0.5, abs(gl_MultiTexCoord1.z - voitureVue)));
    haut = gl_MultiTexCoord1.w + gl_MultiTexCoord1.y;
    loin = -p.z;
    gl_TexCoord[0] = gl_MultiTexCoord0;
    gl_Position = gl_ProjectionMatrix * p;
    // Too close to be seen, and it would cover the whole picture: not drawn at all
    if (loin < mix(0.3, 1.5, dansVoiture))
        gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
}
