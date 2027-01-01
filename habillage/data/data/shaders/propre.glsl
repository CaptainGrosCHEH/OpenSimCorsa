// What is not a number (0 / 0 on a degenerate triangle, for example) would spread as a black patch in the halo and
// in the reflections: one black point instead. A comparison with it is always false.
vec3 propre(vec3 c)
{
    return vec3(c.r >= 0.0 && c.r < 1000.0 ? c.r : 0.0, c.g >= 0.0 && c.g < 1000.0 ? c.g : 0.0, c.b >= 0.0 && c.b < 1000.0 ? c.b : 0.0);
}
// The same test, for those who have something better than black to show
bool sain(vec3 c)
{
    return c.r >= -0.001 && c.r < 1000.0 && c.g >= -0.001 && c.g < 1000.0 && c.b >= -0.001 && c.b < 1000.0;
}
