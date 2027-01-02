#version 120
// Track and scenery: what decor.frag needs at each pixel.
varying vec3 pos;      // seen from the camera
varying vec3 normal;
varying vec3 haut;     // up
varying vec3 cote;     // an axis of the ground
varying vec2 sol;      // place on the ground, in metres

attribute vec4 abrite; // of the plants: open side, hidden part of the sky, see OsgCanopy.cpp
uniform float plantes; // 0: none, "abrite" is not there
varying vec4 toit;

void main()
{
    vec4 p = gl_ModelViewMatrix * gl_Vertex;

    pos = p.xyz / p.w;
    normal = gl_NormalMatrix * gl_Normal;
    // The light 0 of SDRender shines straight down: that is up, whatever the axes of the model
    haut = normalize(gl_LightSource[0].position.xyz);
    toit = plantes > 0.5 ? vec4(gl_NormalMatrix * (abrite.xyz * 2.0 - 1.0), abrite.w) : vec4(haut, 0.0);
    vec3 local = haut * gl_NormalMatrix;
    cote = gl_NormalMatrix * vec3(1.0, 0.0, 0.0);
    sol = abs(local.z) > 0.5 ? gl_Vertex.xy : vec2(gl_Vertex.x, -gl_Vertex.z);
    gl_TexCoord[0] = gl_MultiTexCoord0;
    gl_TexCoord[1] = gl_MultiTexCoord1;
    gl_TexCoord[2] = gl_MultiTexCoord2;
    gl_Position = ftransform();
}
