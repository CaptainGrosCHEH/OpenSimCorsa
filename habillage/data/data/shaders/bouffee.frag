#version 110
varying vec4 teinte;
varying float loin;
varying float sien;
uniform float dansVoiture;  // 1: the eye is in a cabin
uniform float embruns;      // 1: water
uniform sampler2D image0;

void main()
{
    // A car looks back over its own plume, low behind it, not through the thick of it: an estimate
    float a = texture2D(image0, gl_TexCoord[0].xy).a * teinte.a * (1.0 - 0.8 * sien * embruns), d = gl_Fog.density * loin;

    // Too close to the eye, a puff would fill the whole picture at once
    gl_FragColor = vec4(mix(gl_Fog.color.rgb, teinte.rgb, exp(-d * d)), a * smoothstep(mix(0.3, 1.5, dansVoiture), mix(2.0, 4.0, dansVoiture), loin));
}
