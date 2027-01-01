#version 110
varying vec4 teinte;
varying float loin;
varying float sien;
uniform float dansVoiture;  // 1: the eye is in a cabin
uniform float embruns;      // 1: water
varying float haut;
uniform sampler2D image0;

void main()
{
    float motif = texture2D(image0, gl_TexCoord[0].xy).a;

    // Water: thin borders, thick near the ground, and no cut where it meets it
    if (embruns > 0.5)
        motif *= sqrt(motif) * smoothstep(-0.10, 0.25, haut) * (0.35 + 0.65 * exp(-max(haut, 0.0) / 1.5));
    // A car looks back over its own plume, low behind it, not through the thick of it: an estimate
    float a = motif * teinte.a * (1.0 - 0.8 * sien * embruns), d = gl_Fog.density * loin;

    // Too close to the eye, a puff would fill the whole picture at once
    gl_FragColor = vec4(mix(gl_Fog.color.rgb, teinte.rgb, exp(-d * d)), a * smoothstep(mix(0.3, 1.5, dansVoiture), mix(2.0, 4.0, dansVoiture), loin));
}
