// Headlights of the nearest cars, inserted in the other shaders. Each one is an OpenGL light that is
// never switched on, see SDBeams: position and spotDirection in the axes of the camera; diffuse: colour, and
// how dark it is; ambient: half distance between the two lamps, low beam, high beam.
// Low beam as in UN Regulation 112 for right-hand traffic: sharp cut-off 1 % below the horizon, rising
// by 15 degrees to the right. Intensities of a good pair of lamps, an estimate: 40 000 cd for the low beam,
// 160 000 cd for the high one.
uniform int nbPhares;
uniform float matsAllumes;   // lamps of the track: 0 off, else as gl_LightSource[2].diffuse.a

// Lux received at p. retour: part of the light that rough ground sends back to the driver even when it
// comes almost flat: without it a road would be black at 30 m, and it is not.
// mats: lux of the lamps of the track on flat ground there.
vec3 phares(vec3 p, vec3 n, float retour, vec3 mats)
{
    vec3 total = vec3(0.0);
    vec3 haut = normalize(gl_LightSource[0].position.xyz);

    // They come from above: a wall gets about half of it
    if (matsAllumes > 0.0)
        total = mats * (0.6 + 0.4 * dot(n, haut));

    for (int i = 0; i < 6; i++)
    {
        if (i >= nbPhares)
            break;

        vec3 d = p - gl_LightSource[i + 2].position.xyz;
        vec3 f = normalize(gl_LightSource[i + 2].spotDirection);
        float x = dot(d, f);

        if (x < 0.1 || x > 400.0)
            continue;

        vec3 u = normalize(haut - f * dot(haut, f));
        vec4 reglage = gl_LightSource[i + 2].ambient;
        float cote = dot(d, cross(f, u));
        // Each side is lit by its own lamp
        float h = sign(cote) * max(abs(cote) - reglage.x, 0.0) / x, b = dot(d, u) / x;
        float coupure = -0.010 + 0.268 * clamp(h, 0.0, 0.12);
        float bas = 40000.0 * exp(-h * h * 9.0) * exp(min(b - coupure, 0.0) * 13.0)
            * (1.0 - smoothstep(-0.003, 0.004, b - coupure)) + 500.0 * exp(-h * h * 4.0 - b * b * 20.0);
        float route = 160000.0 * exp(-h * h * 90.0 - b * b * 500.0) + 14000.0 * exp(-h * h * 9.0 - b * b * 60.0);
        float r2 = dot(d, d);
        float face = max(dot(n, -d) * inversesqrt(r2), retour);

        total += gl_LightSource[i + 2].diffuse.rgb
            * (reglage.y * bas + reglage.z * route) * face * smoothstep(0.1, 1.0, x) / max(r2, 4.0);
    }

    // The eye and the screen: 0.3 lux is seen, 300 lux do not burn.
    float lux = max(total.r, max(total.g, total.b));

    float nuitLa = nbPhares > 0 ? gl_LightSource[2].diffuse.a : matsAllumes;

    return lux > 0.0 ? total / lux * 1.15 * pow(lux / (lux + 9.0), 0.8) * nuitLa : total;
}
