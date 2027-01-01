#version 110
// Smoke, dust, spray: squares that face the camera, see SDPuffs. gl_Vertex: centre of the puff;
// gl_MultiTexCoord1: where this corner is from there, in metres. Lit by the headlights around.
varying vec4 teinte;
varying float loin;
uniform float lueur;    // 1: gives its own light (sparks)

//@phares

void main()
{
    vec4 p = gl_ModelViewMatrix * gl_Vertex;

    teinte = gl_Color;
    if (nbPhares > 0 && lueur < 0.5)
        teinte.rgb += gl_Color.rgb * 1.6 * phares(p.xyz, normalize(-p.xyz), 0.7);
    p.xy += gl_MultiTexCoord1.xy;
    loin = -p.z;
    gl_TexCoord[0] = gl_MultiTexCoord0;
    gl_Position = gl_ProjectionMatrix * p;
}
