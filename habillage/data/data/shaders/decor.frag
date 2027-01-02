#version 120
// Track and scenery, lit at each pixel. Flat ground in the sun keeps the brightness it had with
// the fixed lighting: only walls, slopes and shadows differ.
varying vec3 pos;
varying vec3 normal;
varying vec3 haut;
varying vec3 cote;
varying vec2 sol;

uniform sampler2D image0;
uniform sampler2D image1;
uniform sampler2D image2;
uniform sampler2D grain;      // relief of tarmac (rg), its height (b), large patches (a)
uniform sampler2D reliefmap;  // "bitume-relief.png"
uniform sampler2D glossmap;   // "bitume-brillance.png"
uniform vec3 images;          // 1: there is an image in this unit
uniform float relief;
uniform float gloss;
uniform float route;          // 1: some tarmac
uniform float feuillage;      // 1: trees, fences: no side is darker
uniform float eau;            // wetness of the ground
uniform float pluie;          // 0: clear sky, 1: covered
uniform float couvert;         // clouds: 0: clear sky, 1: covered, with or without rain
uniform float decorOmbres;     // 1: trees and all the scenery are in the shadow map
uniform float porteeOmbres;    // m, how far the map goes
varying vec4 toit;             // open side of the plants, and part of the sky that they hide
uniform vec3 zenith;          // colour of the sky
uniform float voile;          // how much the rain hides it, see SDSkyDome

//@ombres
//@phares
//@propre
//@reflets
uniform sampler2D sechage;    // water left by the cars, seen from above
uniform vec4 placeSechage;    // its corner, and 1 / its size
uniform sampler2D carteMats;  // light of the lamps of the track, seen from above: square root of lux / 400
uniform vec4 placeMats;
uniform sampler2D flaquesmap; // "bitume-flaques.png": white where water stays
uniform float cuvette;        // 1: there is one

// Smooth noise over tens of metres that does not seem to repeat itself
float taches(vec2 p)
{
    vec2 q = vec2(0.80 * p.x - 0.60 * p.y, 0.60 * p.x + 0.80 * p.y);
    float t = 0.50 * texture2D(grain, p * 0.0113).a + 0.30 * texture2D(grain, q * 0.0371 + 0.31).a + 0.20 * texture2D(grain, q * 0.0917 + 0.77).a;
    return clamp((t - 0.5) * 2.6 + 0.5, 0.0, 1.0);
}

vec3 bumped(vec3 n, vec2 uv)
{
    vec3 dp1 = dFdx(pos), dp2 = dFdy(pos);
    vec2 du1 = dFdx(uv), du2 = dFdy(uv);
    vec3 a = cross(dp2, n), b = cross(n, dp1);
    vec3 t = a * du1.x + b * du2.x;
    vec3 s = a * du1.y + b * du2.y;
    float size = max(dot(t, t), dot(s, s));
    vec3 m = texture2D(reliefmap, uv).xyz * 2.0 - 1.0;

    if (size < 1e-20)
        return n;
    size = inversesqrt(size);
    return normalize(t * size * m.x + s * size * m.y + n * max(m.z, 0.1));
}

void main()
{
    vec4 base = vec4(1.0);

    if (images.x > 0.5) base *= texture2D(image0, gl_TexCoord[0].xy);
    if (images.y > 0.5) base *= texture2D(image1, gl_TexCoord[1].xy);
    if (images.z > 0.5) base *= texture2D(image2, gl_TexCoord[2].xy);

    vec3 v = normalize(-pos), up = normalize(haut), l = normalize(gl_LightSource[1].position.xyz);
    vec3 n = dot(normal, normal) > 1e-6 ? normalize(normal) : up;

    if (dot(n, v) < 0.0)
        n = -n;
    if (relief > 0.5)
        n = bumped(n, gl_TexCoord[0].xy);

    // Tarmac: grey, and lying flat. The grass painted on the same image stays as it is.
    float gris = max(base.r, max(base.g, base.b)) - min(base.r, min(base.g, base.b));
    float bitume = route * (1.0 - smoothstep(0.06, 0.16, gris)) * smoothstep(0.7, 0.9, dot(n, up));
    vec3 lisse = n;
    float creux = 1.0, flaque = 0.0, mouille = eau;

    if (eau > 0.01 && placeSechage.z > 0.0)
    {
        mouille = eau * texture2D(sechage, (sol - placeSechage.xy) * placeSechage.zw).r;
        // The images are darkened for the wetness of the whole track, see TrackCover
        base.rgb *= mix(1.0, (1.0 - 0.45 * min(1.0, 1.6 * mouille)) / (1.0 - 0.45 * min(1.0, 1.6 * eau)), route);
    }

    if (bitume > 0.01)
    {
        vec4 g1 = texture2D(grain, sol * 0.61), g2 = texture2D(grain, sol * 0.173 + vec2(0.37, 0.71));
        float tache = taches(sol * 1.8);
        vec2 bosse = (g1.rg - 0.5) * 1.1 + (g2.rg - 0.5) * 0.5;
        vec3 x = normalize(cote), y = cross(up, x);

        n = normalize(n + bitume * (1.0 - 0.75 * min(1.0, mouille * 1.4)) * (x * bosse.x + y * bosse.y));
        creux = mix(1.0, 0.80 + 0.40 * g1.b, bitume * 0.75) * mix(1.0, 0.94 + 0.12 * tache, bitume);
        // Water stays in the hollows first
        float niveau = mix(0.82, 0.40, mouille);
        flaque = smoothstep(niveau, niveau + 0.10, taches(sol) + 0.10 * (0.5 - g2.b)) * smoothstep(0.15, 0.35, mouille);
        if (cuvette > 0.5)
        {
            // Basins that the track declares: they fill first, and the tyres empty them last
            float fond = texture2D(flaquesmap, gl_TexCoord[0].xy).r, reste = mix(mouille, eau, 0.7 * fond);
            float bord = mix(0.80, 0.15, smoothstep(0.03, 0.5, reste));

            flaque = max(flaque, smoothstep(bord, bord + 0.12, fond + 0.06 * (0.5 - g2.b)) * smoothstep(0.02, 0.10, reste));
            mouille = mix(mouille, max(mouille, 0.9 * eau), flaque * fond);
        }
    }

    // Same colours as the fixed lighting: in the shade, and flat in the sun.
    vec3 abri = clamp(gl_FrontLightModelProduct.sceneColor.rgb, 0.0, 1.0);
    vec3 plein = clamp(gl_FrontLightModelProduct.sceneColor.rgb
        + gl_FrontLightProduct[1].ambient.rgb + gl_FrontLightProduct[1].diffuse.rgb, 0.0, 1.0);
    float incline = max(dot(up, l), 0.25);
    float face = mix(clamp(dot(n, l) / incline, 0.0, 1.35), 1.0, max(feuillage, 0.6 * couvert));
    // Under plants: from the map if they are in it, else, and far away, from what stands around
    float cache = toit.w, flou = 1.0 - 0.55 * cache;
    float vu = mix(ombre(pos, 0.00004), 1.0, smoothstep(0.70, 0.95, -pos.z / porteeOmbres));
    vu *= mix(flou, 1.0, decorOmbres * (1.0 - smoothstep(0.70, 0.95, -pos.z / porteeOmbres)));
    // Clouds: no more sharp shadows, the light comes from the whole sky
    vu = mix(vu, 1.0 - 0.65 * cache, smoothstep(0.1, 0.9, couvert));
    // Strong sun: the shade is deeper than it was. No sun to speak of: the sky lights as before.
    vec3 ecart = plein - abri;
    float fort = (1.0 - couvert) * smoothstep(0.05, 0.30, max(ecart.r, max(ecart.g, ecart.b)));
    float bas = mix(0.84, 0.62, fort), dessus = mix(1.0, 0.86, fort);
    vec3 ciel = abri * mix(mix(bas, dessus, 0.5 + 0.5 * dot(n, up)), dessus, feuillage);
    vec3 soleil = max(plein - abri * dessus, 0.0);

    ciel *= 1.0 - 0.30 * cache;
    if (feuillage > 0.5)
    {
        // A tree is round: its open side catches the light, the inside and the underside do not. A leaf lets
        // some light through: seen against the sun, it shines, yellower.
        vec3 dehors = normalize(toit.xyz);
        float direct = 1.0 - 0.8 * couvert;

        ciel *= 1.06 + 0.18 * dot(dehors, up);
        face = mix(1.0, 0.70 + 0.55 * dot(dehors, l), 0.9 * direct);
        float travers = pow(clamp(dot(-v, l), 0.0, 1.0), 4.0) * direct;
        soleil *= max(face, 0.15) + 0.9 * travers * vec3(1.05, 1.15, 0.45);
        face = 1.0;
    }
    vec3 color = base.rgb * creux * (ciel + soleil * face * vu);

    // A wet road is a mirror: it sends the light of the headlights away, not back
    if (nbPhares > 0 || matsAllumes > 0.0)
    {
        vec2 ici = (sol - placeMats.xy) * placeMats.zw;
        vec3 mats = vec3(0.0);

        if (matsAllumes > 0.0 && ici.x > 0.0 && ici.y > 0.0 && ici.x < 1.0 && ici.y < 1.0)
        {
            mats = texture2D(carteMats, ici).rgb;
            mats *= mats * 400.0;
        }
        color += base.rgb * creux * phares(pos, n, mix(0.45, 0.30 * (1.0 - 0.65 * mouille), bitume), mats);
    }

    vec3 h = normalize(l + v);
    float rasant = 1.0 - clamp(dot(lisse, v), 0.0, 1.0);

    if (bitume > 0.01)
    {
        // Against the light, dry tarmac shines too, widely
        float eclat = pow(max(dot(n, h), 0.0), 28.0) * (0.10 + 0.75 * pow(rasant, 4.0));
        color += bitume * eclat * vu * soleil * (1.0 - 0.6 * pluie);
    }
    if (mouille > 0.02 && route > 0.5)
    {
        float film = clamp(mouille * 1.5, 0.0, 1.0) * mix(0.72, 1.0, flaque) * smoothstep(0.7, 0.9, dot(lisse, up));
        vec3 m = normalize(mix(n, lisse, 0.55 + 0.40 * flaque));
        vec3 r = reflect(-v, m);
        float leve = clamp(dot(r, up), 0.0, 1.0);
        vec3 reflet = mix(gl_Fog.color.rgb, zenith, sqrt(leve) * exp(-voile / max(leve, 0.01)));

        // Cars, lights, trees: near, where the eye tells them apart
        if (film > 0.05 && pos.z > -220.0 && imageUtile(pos))
        {
            vec4 vrai = reflets(pos + up * 0.02, reflect(-v, lisse), mix(0.30, 0.02, flaque));
            reflet = mix(reflet, vrai.rgb, vrai.a * smoothstep(-220.0, -140.0, pos.z));
        }
        float f = 0.02 + 0.98 * pow(1.0 - clamp(dot(m, v), 0.0, 1.0), 5.0);

        color = mix(color, reflet, clamp(f * film, 0.0, 0.85));
        color += film * (0.3 + 2.0 * f) * pow(max(dot(m, h), 0.0), mix(120.0, 500.0, flaque)) * vu * soleil
            * (1.0 - 0.9 * pluie) * 2.0;
    }
    if (gloss > 0.5)
    {
        float g = texture2D(glossmap, gl_TexCoord[0].xy).r;
        color += g * g * vu * soleil * pow(max(dot(n, h), 0.0), exp2(mix(3.0, 8.0, g))) * 1.2;
    }

    if (!sain(color))
        color = base.rgb * abri;

    float d = gl_Fog.density * pos.z;

    gl_FragColor = vec4(min(propre(mix(gl_Fog.color.rgb, color, exp(-d * d))), vec3(2.5)), base.a * gl_FrontMaterial.diffuse.a);
}
