#version 110
// From the light of the scene to the screen. Dark and middle tones do not change: the
// dashboard must stay readable. Only what was simply cut at white is rounded off.
varying vec2 uv;
uniform sampler2D scene;
uniform sampler2D halo;
uniform sampler2D creux;
uniform float forceCreux;
uniform vec2 tailleCreux;

void main()
{
    vec3 c = max(texture2D(scene, uv).rgb, 0.0);

#ifdef CREUX
    // Averaged over the pattern of image-creux.frag
    vec2 coin = (floor(uv * tailleCreux - 0.5) + 1.0) / tailleCreux, pas = 1.0 / tailleCreux;
    float s = texture2D(creux, coin - pas).r + texture2D(creux, coin + pas).r
        + texture2D(creux, coin + pas * vec2(-1.0, 1.0)).r + texture2D(creux, coin + pas * vec2(1.0, -1.0)).r;
    c *= mix(1.0, 0.25 * s, forceCreux);
#endif

    vec3 l = pow(min(c, vec3(2.5)), vec3(2.2)) + texture2D(halo, uv).rgb * 0.22;

    // Above 0.55, light tends to white without reaching it at once
    float m = max(l.r, max(l.g, l.b));
    float doux = m > 0.55 ? 0.55 + 0.45 * (1.0 - exp(-(m - 0.55) / 0.52)) : m;
    l *= doux / max(m, 1e-4);
    l = mix(l, vec3(doux), smoothstep(1.2, 6.0, m) * 0.7);

    c = pow(l, vec3(1.0 / 2.2));
    // Less banding in the sky
    c += (fract(52.9829 * fract(dot(gl_FragCoord.xy, vec2(0.06711, 0.00584)))) - 0.5) / 255.0;
    gl_FragColor = vec4(c, 1.0);
}
