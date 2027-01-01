#version 110
// What gives its own light (sun, lamps, flames): brighter than white, so that it glows in the final image.
uniform sampler2D image0;
uniform float force;
uniform float brume;   // 1: fades in the fog

void main()
{
    vec4 c = texture2D(image0, gl_TexCoord[0].xy) * gl_Color;
    float z = 1.0 / gl_FragCoord.w;
    float d = gl_Fog.density * z * brume;

    gl_FragColor = vec4(mix(gl_Fog.color.rgb, c.rgb * force, exp(-d * d)), c.a);
}
