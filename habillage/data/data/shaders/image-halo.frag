#version 110
// Halo: each size is made from the one above (ETAPE 0: what is brighter than white, 1: smaller, 2: larger again).
varying vec2 uv;
uniform sampler2D source;
uniform vec2 pas;      // a pixel of the source

//@propre

vec3 lire(vec2 p)
{
    vec3 c = min(propre(texture2D(source, p).rgb), vec3(2.5));
#if ETAPE == 0
    float m = max(c.r, max(c.g, c.b));
    c *= c;                                            // light, no more a picture
    c *= smoothstep(0.97, 1.35, m);
    c /= 1.0 + max(c.r, max(c.g, c.b));                // one lone bright pixel does not blink
#endif
    return c;
}

void main()
{
#if ETAPE == 2
    vec3 c = 4.0 * lire(uv);
    c += 2.0 * (lire(uv + pas * vec2(1.0, 0.0)) + lire(uv - pas * vec2(1.0, 0.0))
        + lire(uv + pas * vec2(0.0, 1.0)) + lire(uv - pas * vec2(0.0, 1.0)));
    c += lire(uv + pas) + lire(uv - pas) + lire(uv + pas * vec2(1.0, -1.0)) + lire(uv + pas * vec2(-1.0, 1.0));
    gl_FragColor = vec4(c / 16.0, 1.0);
#else
    vec3 c = 2.0 * lire(uv);
    c += lire(uv + pas) + lire(uv - pas) + lire(uv + pas * vec2(1.0, -1.0)) + lire(uv + pas * vec2(-1.0, 1.0));
    gl_FragColor = vec4(c / 6.0, 1.0);
#endif
}
