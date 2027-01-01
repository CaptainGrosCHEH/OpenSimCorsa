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
uniform vec4 pivots;        // axes of the two blades
uniform vec2 tailleVitre;   // m, of the whole image
uniform vec3 balai1;        // reach (m), direction at rest and sweep (rad), anticlockwise
uniform vec3 balai2;
uniform float vitesse;      // 0 stopped to 1 fast: the air flattens the drops and pushes them up

//@propre
//@reflets

float hasard(vec2 p)
{
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

// How far along its sweep this blade wipes that place: 0 at rest, 1 at the end. Negative: never
float passage(vec2 uv, vec2 pivot, vec3 b)
{
    vec2 q = (uv - pivot) * tailleVitre;
    float r = length(q), a = mod((atan(q.y, q.x) - b.y) * sign(b.z) + 0.2, 6.28318) - 0.2;

    return r > b.x || r < 0.12 * b.x || a < 0.0 || a > abs(b.z) ? -1.0 : a / abs(b.z);
}

// When this blade last went over a place
float dernier(float a)
{
    if (a < 0.0 || dernierCoup < 0.0)
        return -1000.0;

    // open = (1 - cos(2 pi x)) / 2, so the blade passes twice
    float aller = acos(1.0 - 2.0 * clamp(a, 0.0, 1.0)) / 6.28318, maintenant = (temps - dernierCoup) / dureeCoup;

    if (maintenant >= 1.0 - aller) return dernierCoup + (1.0 - aller) * dureeCoup;
    if (maintenant >= aller) return dernierCoup + aller * dureeCoup;
    return dernierCoup - aller * dureeCoup;     // the sweep before, if it was raining already
}

float essuye(vec2 uv)
{
    return max(dernier(passage(uv, pivots.xy, balai1)), dernier(passage(uv, pivots.zw, balai2)));
}

// One drop at most in each square. xy: which way it bends, z: how solid
vec3 couche(vec2 uv, vec2 grille, float vie, float graine, float sec)
{
    vec2 p = uv * grille, c = floor(p);
    float h = hasard(c + graine), t = temps / vie + h, n = floor(t), ne = (n - h) * vie;

    if (hasard(c * 1.7 + n + graine) > gouttes || ne < sec)
        return vec3(0.0);

    vec2 centre = c + 0.25 + 0.5 * vec2(hasard(c + n * 3.1 + graine), hasard(c * 2.3 + n + graine));
    vec2 d = p - centre;
    float taille = (0.16 + 0.22 * hasard(c + 9.0 * graine + n)) * smoothstep(0.0, 0.06, t - n) * (1.0 - smoothstep(0.85, 1.0, t - n));

    d.y *= 1.0 - 0.45 * vitesse;
    d.y -= vitesse * 0.10 * sin(p.y * 9.0) * taille;
    // A drop that has just been born has no size: dividing by it gave colours hundreds of times below black
    d /= max(taille, 0.001);
    float r = length(d);

    return r < 1.0 && taille > 0.01 ? vec3(d, smoothstep(1.0, 0.75, r)) : vec3(0.0);
}

void main()
{
    vec2 uv = gl_TexCoord[0].xy;

    if (gouttes < 0.01 || vueDerniere.z <= 0.0)
        discard;

    float sec = essuye(uv);
    vec3 g = couche(uv, vec2(46.0, 24.0), 7.0, 1.0, sec);
    vec3 f = couche(uv, vec2(120.0, 62.0), 4.0, 5.0, sec);

    if (f.z > g.z) g = vec3(f.xy, f.z * 0.8);
    if (g.z < 0.02)
        discard;

    // What is behind, from the other side of the drop, darker at its edge
    vec2 ici = gl_FragCoord.xy / tailleDerniere;
    vec2 la = clamp(ici - g.xy * vec2(0.035, 0.060), vueDerniere.xy + 0.002, vueDerniere.xy + vueDerniere.zw - 0.002);
    vec4 image = lireDerniere(la);

    if (image.a < 0.5)
        discard;

    vec3 c = image.rgb * max(1.05 - 0.45 * dot(g.xy, g.xy), 0.0);
    c += 0.10 * smoothstep(0.35, 0.0, distance(g.xy, vec2(-0.35, 0.45)));

    gl_FragColor = vec4(clamp(propre(c), 0.0, 2.5), g.z * 0.85);
}
