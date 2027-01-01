// The former picture, inserted in the other shaders: what water reflects or bends. See FinalImage.
uniform sampler2D derniere;
uniform sampler2D dernierFond;
uniform vec4 vueDerniere;       // part of the picture where the scene is: corner and size, 0 if there is none
uniform vec2 tailleDerniere;    // of the whole window, in points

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
vec4 reflets(vec3 p, vec3 r, float flou)
{
    float pas = 0.35, avant = 0.0, t = pas * (0.6 + 0.8 * fract(52.9829 * fract(dot(gl_FragCoord.xy, vec2(0.06711, 0.00584)))));

    for (int i = 0; i < 28; i++)
    {
        vec3 q = p + r * t;

        if (q.z > -0.2)
            break;

        vec3 e = dansImage(q);
        vec2 bord = (e.xy - vueDerniere.xy) / vueDerniere.zw;

        if (bord.x < 0.0 || bord.x > 1.0 || bord.y < 0.0 || bord.y > 1.0)
            break;

        float devant = e.z - fond(e.xy);

        if (devant > 0.0 && devant < 0.3 + 0.8 * (t - avant))
        {
            // Between this step and the one before
            float a = avant, b = t;
            for (int k = 0; k < 4; k++)
            {
                float m = 0.5 * (a + b);
                vec3 f = dansImage(p + r * m);
                if (f.z > fond(f.xy)) b = m; else a = m;
            }
            e = dansImage(p + r * b);
            bord = (e.xy - vueDerniere.xy) / vueDerniere.zw;
            vec2 marge = smoothstep(0.0, 0.08, bord) * smoothstep(0.0, 0.08, 1.0 - bord);
            // Small waves stretch the image up and down, hardly sideways
            vec2 pasFlou = vec2(0.12, 1.0) * flou * b / e.z * vueDerniere.w;
            vec3 c = vec3(0.0);
            float g = fract(52.9829 * fract(dot(gl_FragCoord.xy, vec2(0.00584, 0.06711)))) - 0.5;
            for (int k = -3; k <= 3; k++)
                c += min(texture2D(derniere, e.xy + pasFlou * vec2(mod(float(k) * 2.0, 3.0) - 1.0, (float(k) + g) / 3.5)).rgb, vec3(3.0));
            return vec4(c / 7.0, marge.x * marge.y);
        }
        avant = t;
        pas *= 1.2;
        t += pas;
    }
    return vec4(0.0);
}
