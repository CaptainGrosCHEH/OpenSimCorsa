varying vec3 normal;
varying vec3 pos;
uniform sampler2D diffusemap;
uniform vec3 pv;
uniform vec4 specularColor;
uniform float smoothness;
uniform vec3 lightpos;
uniform vec4 lightpower;
uniform vec4 ambientColor;

void main()
{
	vec3 v = normalize(gl_ModelViewMatrix*vec4(pv,1.0)-pos);
	vec3 l = normalize(vec4(lightpos,1.0)-gl_ModelViewMatrix*vec4(0.0,0.0,0.0,1.0));
	vec3 h = normalize(l+v);
	float cosTh = max(0.0,dot(normal,h));
	float cosTi = max(0.0,dot(normal,l));
	vec4 diffuse =  texture2D(diffusemap, vec2(gl_TexCoord[0]));
	vec4 fcolor  = 	ambientColor*diffuse+(diffuse/3.14 + (smoothness+2)*specularColor*pow(cosTh,smoothness))*lightpower*cosTi;
	gl_FragColor  = fcolor;
}
