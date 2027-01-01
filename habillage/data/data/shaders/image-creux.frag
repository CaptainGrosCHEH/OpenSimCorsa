#version 120
// Less light from the sky in the hollows, under the cars and where walls meet the ground.
varying vec2 uv;
uniform sampler2D profondeur;
uniform vec4 projection;   // P[0][0], P[1][1], P[2][2], P[3][2]
uniform vec2 centre;       // P[2][0], P[2][1]
uniform vec2 taille;       // of this image, in pixels
uniform vec4 vue;          // part of the window: x, y, width, height

float loin(vec2 p)
{
    float z = texture2D(profondeur, p).r * 2.0 - 1.0;
    return projection.w / (z + projection.z);
}
vec3 place(vec2 p)
{
    float d = loin(p);
    vec2 c = (p - vue.xy) / vue.zw * 2.0 - 1.0;
    return vec3((c + centre) * d / projection.xy, -d);
}

void main()
{
    vec3 p = place(uv);
    vec2 px = 1.0 / taille;

    if (-p.z > 90.0 || uv.x < vue.x || uv.y < vue.y || uv.x > vue.x + vue.z || uv.y > vue.y + vue.w)
    {
        gl_FragColor = vec4(1.0, 1.0, 1.0, 1.0);
        return;
    }

    // The side without an edge gives the slope
    vec3 r = place(uv + vec2(px.x, 0.0)) - p, g = p - place(uv - vec2(px.x, 0.0));
    vec3 h = place(uv + vec2(0.0, px.y)) - p, b = p - place(uv - vec2(0.0, px.y));
    vec3 n = normalize(cross(abs(r.z) < abs(g.z) ? r : g, abs(h.z) < abs(b.z) ? h : b));

    // 45 cm around, less inside a cabin
    float rayon = clamp(0.14 * -p.z, 0.06, 0.45);
    vec2 ecran = 0.5 * rayon * projection.xy * vue.zw / -p.z;
    // 16 directions, averaged by image-finale.frag
    vec2 g4 = mod(floor(gl_FragCoord.xy), 4.0);
    float a = 6.2832 / 16.0 * mod((g4.x + 4.0 * g4.y) * 7.0, 16.0);
    float noir = 0.0;

    for (int i = 0; i < 10; i++)
    {
        float k = (float(i) + 0.6) / 10.0;
        float t = a + float(i) * 2.39996;
        vec3 q = place(uv + vec2(cos(t), sin(t)) * k * ecran) - p;
        float d2 = dot(q, q);
        float f = max(0.0, 1.0 - d2 / (rayon * rayon));
        noir += f * f * max(0.0, (dot(q, n) - 0.012 - 0.004 * -p.z) / sqrt(d2 + 1e-6));
    }
    float reste = clamp(1.0 - 0.30 * noir, 0.0, 1.0);

    gl_FragColor = vec4(mix(reste, 1.0, smoothstep(45.0, 90.0, -p.z)), 0.0, 0.0, 1.0);
}
