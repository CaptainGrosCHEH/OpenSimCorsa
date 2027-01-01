// The former picture, inserted in the other shaders: what water reflects or bends. See FinalImage.
uniform sampler2D derniere;
uniform sampler2D dernierFond;
uniform vec4 vueDerniere;       // part of the picture where the scene is: corner and size, 0 if there is none
uniform vec2 tailleDerniere;    // of the whole window, in points

// a: 0 where nothing can be used, see image-derniere.frag. Needs propre.glsl
vec4 lireDerniere(vec2 uv)
{
    vec4 c = texture2D(derniere, uv);

    c.rgb /= max(c.a, 0.001);
    return c.a > 0.01 && sain(c.rgb) ? vec4(clamp(c.rgb, 0.0, 2.5), 1.0) : vec4(0.0);
}

// Place in the picture of a point seen from the camera. z: how far it is
vec3 dansImage(vec3 p)
{
    vec4 c = gl_ProjectionMatrix * vec4(p, 1.0);
    return vec3(vueDerniere.xy + vueDerniere.zw * (c.xy / c.w * 0.5 + 0.5), -p.z);
}

// Mirrors, and the images reflected by the cars, have another camera: nothing for them
bool imageUtile(vec3 p)
{
    return vueDerniere.z > 0.0 && distance(dansImage(p).xy * tailleDerniere, gl_FragCoord.xy) < 3.0;
}

float fond(vec2 uv)
{
    return gl_ProjectionMatrix[3].z / (texture2D(dernierFond, uv).r * 2.0 - 1.0 + gl_ProjectionMatrix[2].z);
}

// What is met from p in the direction r. a: 0 nothing, the sky then
// flou: how rough the water is, 0 for a mirror
// The ray is followed by equal steps on the screen, not in the world: no thin thing is jumped over.
vec4 reflets(vec3 p, vec3 r, float flou)
{
    float loin = r.z > 0.0 ? min(400.0, (-0.25 - p.z) / r.z) : 400.0;

    if (loin < 0.1)
        return vec4(0.0);

    vec3 e0 = dansImage(p), e1 = dansImage(p + r * loin);
    vec2 chemin = e1.xy - e0.xy, coin = vueDerniere.xy, fin = coin + vueDerniere.zw;
    // Up to the edge of the picture
    vec2 reste = mix(e0.xy - coin, fin - e0.xy, step(0.0, chemin)) / max(abs(chemin), 1e-5);
    float bout = clamp(min(reste.x, reste.y), 0.0, 1.0);
    float k0 = 1.0 / e0.z, k1 = 1.0 / e1.z;
    // Far away the road itself is a few points high: the first ones would meet it
    float debut = 2.2 / max(length(chemin * tailleDerniere) * 0.5, 0.001);
    float pas = max(bout - debut, 0.0) / 44.0;
    float u = debut + pas * (0.3 + 0.7 * fract(52.9829 * fract(dot(gl_FragCoord.xy, vec2(0.06711, 0.00584)))));
    float avant = debut, zAvant = 1.0 / mix(k0, k1, min(debut, 1.0)), trouve = 0.0;

    for (int i = 0; i < 44 && u < bout; i++)
    {
        float z = 1.0 / mix(k0, k1, u), f = fond(e0.xy + chemin * u);

        // It went in between the front and the back of what is there. The back is not known: a guess,
        // large far away, or trees had holes between their leaves
        if (z > f + 0.02 + 0.003 * z && zAvant < f + 0.8 + 0.06 * f + 0.4 * max(f - 25.0, 0.0))
        {
            float a = avant, b = u;
            for (int k = 0; k < 4; k++)
            {
                float m = 0.5 * (a + b);
                if (1.0 / mix(k0, k1, m) > fond(e0.xy + chemin * m)) b = m; else a = m;
            }
            u = b;
            trouve = 1.0;
            break;
        }
        avant = u;
        zAvant = z;
        u += pas;
    }

    vec2 la;
    float part, devant;   // part: how much of the way to the eye the ray has done, what spreads the blur

    if (trouve > 0.5)
    {
        float z = 1.0 / mix(k0, k1, u);
        la = e0.xy + chemin * u;
        part = min(loin * k1 * u / mix(k0, k1, u) / z, 1.5);
        devant = 0.5 * z;
    }
    else
    {
        // Nothing: what is very far in that direction, hills, trees and sky of the picture itself
        vec4 c = gl_ProjectionMatrix * vec4(r, 0.0);
        if (c.w < 0.05)
            return vec4(0.0);
        la = coin + vueDerniere.zw * (c.xy / c.w * 0.5 + 0.5);
        part = 1.0;
        devant = 25.0;
    }

    // Small waves stretch the image up and down, hardly sideways
    vec2 etale = vec2(0.16, 1.0) * flou * part * vueDerniere.w;
    float g = fract(52.9829 * fract(dot(gl_FragCoord.xy, vec2(0.00584, 0.06711)))) - 0.5, total = 0.0;
    vec4 somme = vec4(0.0);

    for (int k = -6; k <= 6; k++)
    {
        float h = (float(k) + g) / 6.5, poids = 1.0 - 0.75 * h * h;
        vec2 uv = la + etale * vec2(mod(float(k) * 5.0 + 30.0, 13.0) / 6.0 - 1.0, h);
        vec2 bord = (uv - coin) / vueDerniere.zw;
        vec2 marge = smoothstep(0.0, 0.10, bord) * smoothstep(0.0, 0.10, 1.0 - bord);
        vec4 c = lireDerniere(clamp(uv, coin + 0.001, fin - 0.001));

        // Not what stands in front of it, as a pillar of the car
        somme += vec4(c.rgb, 1.0) * c.a * poids * marge.x * marge.y * smoothstep(0.6 * devant, devant, fond(uv));
        total += poids;
    }
    return somme.a > 0.001 ? vec4(somme.rgb / somme.a, somme.a / total) : vec4(0.0);
}
