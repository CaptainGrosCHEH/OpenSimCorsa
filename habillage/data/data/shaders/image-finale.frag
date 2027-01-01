#version 110
// From the light of the scene to the screen.
varying vec2 uv;
uniform sampler2D scene;
uniform sampler2D halo;
uniform sampler2D creux;
uniform float forceCreux;
uniform vec2 tailleCreux;

//@courbe

//@propre

void main()
{
    vec3 c = propre(max(texture2D(scene, uv).rgb, 0.0));

#ifdef CREUX
    // Averaged over the pattern of image-creux.frag
    vec2 coin = (floor(uv * tailleCreux - 0.5) + 1.0) / tailleCreux, pas = 1.0 / tailleCreux;
    float s = texture2D(creux, coin - pas).r + texture2D(creux, coin + pas).r
        + texture2D(creux, coin + pas * vec2(-1.0, 1.0)).r + texture2D(creux, coin + pas * vec2(1.0, -1.0)).r;
    c *= mix(1.0, 0.25 * s, forceCreux);
#endif

    c = courbe(pow(min(c, vec3(2.5)), vec3(2.2)) + texture2D(halo, uv).rgb * 0.22);
    // Less banding in the sky
    c += (fract(52.9829 * fract(dot(gl_FragCoord.xy, vec2(0.06711, 0.00584)))) - 0.5) / 255.0;
    gl_FragColor = vec4(c, 1.0);
}
