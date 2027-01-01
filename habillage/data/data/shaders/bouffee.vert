#version 110
// Smoke, dust, spray: squares that face the camera, see SDPuffs. gl_Vertex: centre of the puff;
// gl_MultiTexCoord1: where this corner is from there, in metres, and the car that threw it. Lit by the headlights around.
varying vec4 teinte;
varying float loin;
uniform float voitureVue;   // the car of the camera
uniform float vueMiroir;       // 1: this is a picture of its mirrors
varying float sien;         // 1: thrown by this car, seen in its own mirrors
uniform float lueur;    // 1: gives its own light (sparks)

//@phares

void main()
{
    vec4 p = gl_ModelViewMatrix * gl_Vertex;

    teinte = gl_Color;
    if (nbPhares > 0 && lueur < 0.5)
        teinte.rgb += gl_Color.rgb * 1.6 * phares(p.xyz, normalize(-p.xyz), 0.7, vec3(0.0));
    p.xy += gl_MultiTexCoord1.xy;
    sien = vueMiroir * (1.0 - step(0.5, abs(gl_MultiTexCoord1.z - voitureVue)));
    loin = -p.z;
    gl_TexCoord[0] = gl_MultiTexCoord0;
    gl_Position = gl_ProjectionMatrix * p;
}
