#version 110
// The picture kept for the next one, at half its size: what water reflects or bends. Points that are not a colour
// are left out, a: 0 where there is none. Kept, they came back in each picture and grew.
varying vec2 uv;
uniform sampler2D scene;
uniform vec2 pas;      // a pixel of the scene

//@propre

vec4 un(vec2 p)
{
    vec3 c = texture2D(scene, p).rgb;
    return sain(c) ? vec4(clamp(c, 0.0, 2.5), 1.0) : vec4(0.0);
}

void main()
{
    vec2 d = 0.5 * pas;
    gl_FragColor = 0.25 * (un(uv + d) + un(uv - d) + un(uv + vec2(d.x, -d.y)) + un(uv + vec2(-d.x, d.y)));
}
