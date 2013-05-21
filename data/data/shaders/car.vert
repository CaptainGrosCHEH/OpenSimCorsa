varying vec3 normal;
varying vec3 pos;



void main()
{
gl_TexCoord[0] = gl_MultiTexCoord0;
normal = normalize(gl_NormalMatrix * gl_Normal);
gl_Position = ftransform();
pos = vec3(gl_ModelViewMatrix*gl_Vertex);
}

