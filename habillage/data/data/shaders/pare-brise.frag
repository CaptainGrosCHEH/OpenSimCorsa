#version 110
// Drops on a windscreen, over its own image. Each one bends what is behind it, upside down as a lens does.
// Image coordinates from 0 to 1, u to the right and v upwards, as the driver sees it.
uniform float gouttes;      // how hard it rains on the glass: 0 to 1
uniform float temps;        // s
uniform float balai;        // where the blades are: 0 at rest, 1 at the end
uniform float retour;       // 1: on their way back
uniform float dernierCoup;  // s, when the last sweep began. Negative: never
uniform float dureeCoup;    // s, there and back
uniform float sensBalai;    // 1 or -1: side they lie on
uniform float vitesse;      // 0 stopped to 1 fast: the air flattens the drops and pushes them up

//@reflets

float hasard(vec2 p)
{
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

// When a blade last went over this place. -1e3: never
float essuye(vec2 uv)
{
    vec2 g = vec2((uv.x - 0.30) * 1.9, uv.y + 0.08), d = vec2((uv.x - 0.72) * 1.9, uv.y + 0.08);
    vec2 q = length(g) < length(d) ? g : d;
    float r = length(q), a = atan(q.y, q.x * sensBalai) / 3.14159;  // 0: lying, 0.55: end of the sweep

    if (r > 0.86 || a > 0.56 || dernierCoup < 0.0)
        return -1000.0;

    // open = (1 - cos(2 pi x)) / 2, so the blades pass twice
    float aller = acos(1.0 - 2.0 * clamp(a / 0.56, 0.0, 1.0)) / 6.28318, maintenant = (temps - dernierCoup) / dureeCoup;

    if (maintenant >= 1.0 - aller) return dernierCoup + (1.0 - aller) * dureeCoup;
    if (maintenant >= aller) return dernierCoup + aller * dureeCoup;
    return dernierCoup - aller * dureeCoup;     // the sweep before, if it was raining already
}

// One drop at most in each square. xy: which way it bends, z: how solid
vec3 couche(vec2 uv, vec2 grille, float vie, float graine, float propre)
{
    vec2 p = uv * grille, c = floor(p);
    float h = hasard(c + graine), t = temps / vie + h, n = floor(t), ne = (n - h) * vie;

    if (hasard(c * 1.7 + n + graine) > gouttes || ne < propre)
        return vec3(0.0);

    vec2 centre = c + 0.25 + 0.5 * vec2(hasard(c + n * 3.1 + graine), hasard(c * 2.3 + n + graine));
    vec2 d = p - centre;
    float taille = (0.16 + 0.22 * hasard(c + 9.0 * graine + n)) * smoothstep(0.0, 0.06, t - n) * (1.0 - smoothstep(0.85, 1.0, t - n));

    d.y *= 1.0 - 0.45 * vitesse;
    d.y -= vitesse * 0.10 * sin(p.y * 9.0) * taille;
    float r = length(d) / max(taille, 0.001);

    return r < 1.0 ? vec3(d / taille, smoothstep(1.0, 0.75, r)) : vec3(0.0);
}

void main()
{
    vec2 uv = gl_TexCoord[0].xy;

    if (gouttes < 0.01 || vueDerniere.z <= 0.0)
        discard;

    float propre = essuye(uv);
    vec3 g = couche(uv, vec2(46.0, 24.0), 7.0, 1.0, propre);
    vec3 f = couche(uv, vec2(120.0, 62.0), 4.0, 5.0, propre);

    if (f.z > g.z) g = vec3(f.xy, f.z * 0.8);
    if (g.z < 0.02)
        discard;

    // What is behind, from the other side of the drop, darker at its edge
    vec2 ici = gl_FragCoord.xy / tailleDerniere;
    vec2 la = clamp(ici - g.xy * vec2(0.035, 0.060), vueDerniere.xy + 0.002, vueDerniere.xy + vueDerniere.zw - 0.002);
    vec3 c = min(texture2D(derniere, la).rgb, vec3(2.5)) * (1.05 - 0.45 * dot(g.xy, g.xy));
    c += 0.10 * smoothstep(0.35, 0.0, distance(g.xy, vec2(-0.35, 0.45)));

    gl_FragColor = vec4(c, g.z * 0.85);
}
