// Shadow of the sun, inserted in the other shaders. The map, its coordinates and its texture
// unit (3) come from osgShadow::LightSpacePerspectiveShadowMap, see SDRender::ShadowedScene().
#ifdef OMBRES
uniform sampler2DShadow carteOmbres;
uniform float finesseOmbres;    // size of one point of the map

float ombre(vec3 p, float biais)
{
    vec4 e = vec4(p, 1.0);
    vec4 c = vec4(dot(e, gl_EyePlaneS[3]), dot(e, gl_EyePlaneT[3]), dot(e, gl_EyePlaneR[3]), dot(e, gl_EyePlaneQ[3]));

    if (c.w <= 0.0)
        return 1.0;
    c.xyz /= c.w;
    if (c.x < 0.0 || c.x > 1.0 || c.y < 0.0 || c.y > 1.0 || c.z > 1.0)
        return 1.0;

    // About 4 cm of penumbra, but never less than a point of the map: no stairs.
    vec2 dx = dFdx(c.xy), dy = dFdy(c.xy);
    float metre = (length(dx) + length(dy)) / max(length(dFdx(p)) + length(dFdy(p)), 1e-5);
    float r = clamp(0.04 * metre, 1.1 * finesseOmbres, 3.5 * finesseOmbres);
    float a = 6.2832 * fract(52.9829 * fract(dot(gl_FragCoord.xy, vec2(0.06711, 0.00584))));
    mat2 t = mat2(cos(a), sin(a), -sin(a), cos(a)) * r;
    float s = 0.0;

    // A slope seen from the sun must not shade itself over that width
    float pente = (abs(dFdx(c.z)) + abs(dFdy(c.z))) / max(length(dx) + length(dy), 1e-7);
    c.z -= biais + min(pente, 3.0) * (r + finesseOmbres);
    s += shadow2D(carteOmbres, vec3(c.xy, c.z)).r;
    s += shadow2D(carteOmbres, vec3(c.xy + t * vec2(0.53, 0.00), c.z)).r;
    s += shadow2D(carteOmbres, vec3(c.xy + t * vec2(-0.49, 0.45), c.z)).r;
    s += shadow2D(carteOmbres, vec3(c.xy + t * vec2(0.07, -0.79), c.z)).r;
    s += shadow2D(carteOmbres, vec3(c.xy + t * vec2(0.52, 0.68), c.z)).r;
    s += shadow2D(carteOmbres, vec3(c.xy + t * vec2(-0.90, -0.16), c.z)).r;
    s += shadow2D(carteOmbres, vec3(c.xy + t * vec2(0.80, -0.51), c.z)).r;
    s += shadow2D(carteOmbres, vec3(c.xy + t * vec2(-0.25, 0.96), c.z)).r;
    return s * 0.125;
}
#else
float ombre(vec3 p, float biais) { return 1.0; }
#endif
