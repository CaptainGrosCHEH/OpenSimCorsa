varying vec3 normal;
varying vec3 pos;
uniform sampler2D diffusemap;
uniform samplerCube reflectionmap;
uniform vec4 specularColor;
uniform float smoothness;
uniform vec3 lightvector;
uniform vec4 lightpower;
uniform vec4 ambientColor;

void main()
{
        //vec3 delta_normal = texture2D(normalmap, vec2(gl_TexCoord[0]));
        //vec3 norma = normalize(normal+delta_normal);
        vec3 norma = normal;
        vec3 v = normalize(-pos);
	vec3 l = normalize(lightvector);
        vec3 h = normalize(l+v);
        vec3 reflectDirection = reflect(v,normal);

        float cosTh = max(0.0,dot(norma,h));
        float cosTi = max(0.0,dot(norma,l));

        vec4 diffuse =  texture2D(diffusemap, vec2(gl_TexCoord[0]));
        vec4 fcolor  = 	ambientColor*diffuse+(diffuse+ smoothness*specularColor*pow(cosTh,smoothness))*lightpower*cosTi;
        vec3 envcolor = vec3(textureCube(reflectionmap,reflectDirection));


        //envcolor = mix(envcolor,fcolor,0.5);
        gl_FragColor  = 0.1*vec4(envcolor,1.0)+fcolor;
}
