// Dark and middle tones do not change: the dashboard must stay readable. Only what was simply
// cut at white is rounded off. l: light, not yet raised to 1 / 2.2
vec3 courbe(vec3 l)
{
    // Above 0.55, light tends to white without reaching it at once
    float m = max(l.r, max(l.g, l.b));
    float doux = m > 0.55 ? 0.55 + 0.45 * (1.0 - exp(-(m - 0.55) / 0.52)) : m;
    l *= doux / max(m, 1e-4);
    l = mix(l, vec3(doux), smoothstep(1.2, 6.0, m) * 0.7);
    return pow(l, vec3(1.0 / 2.2));
}
