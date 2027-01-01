#version 110
varying vec4 teinte;
varying float loin;
uniform sampler2D image0;

void main()
{
    float a = texture2D(image0, gl_TexCoord[0].xy).a * teinte.a, d = gl_Fog.density * loin;

    // Too close to the eye, a puff would fill the whole picture at once
    gl_FragColor = vec4(mix(gl_Fog.color.rgb, teinte.rgb, exp(-d * d)), a * smoothstep(0.3, 2.0, loin));
}
