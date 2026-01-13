#define INFINITY 10000.0

const uint MaterialLambertian = 0;
const uint MaterialMetallic = 1;
const uint MaterialDielectric = 2;
const uint MaterialIsotropic = 3;
const uint MaterialDiffuseLight = 4;

struct Material
{
	vec4 Diffuse;
	int DiffuseTextureId;
	float Fuzziness;
	float RefractionIndex;
	uint MaterialModel;
};

struct BsdfSampleRec
{
  vec3  L;
  vec3  f;
  float pdf;
};

struct RayT
{
	vec3 origin;
	vec3 direction;
	uint RandomSeed;
};

struct GltfShadeMaterial
{
  // 0
  vec4 pbrBaseColorFactor;
  // 4
  int   pbrBaseColorTexture;
  float pbrMetallicFactor;
  float pbrRoughnessFactor;
  int   pbrMetallicRoughnessTexture;
  // 8
  int emissiveTexture;
  int _pad0;
  // 10
  vec4 emissiveFactor;
//   int  alphaMode;
  // 14
//   float alphaCutoff;
  int   doubleSided;
  int   normalTexture;
  float normalTextureScale;
// just use this 
 
 
  // 18
  mat4 uvTransform;
  // 22
  int unlit;

  float transmissionFactor;
  int   transmissionTexture;

  float ior;
  // 26
  vec4  anisotropyDirection;
  float anisotropy;
  // 30
  vec4  attenuationColor;
  float thicknessFactor;  // 34
  int   thicknessTexture;
  float attenuationDistance;
  // --
  float clearcoatFactor;
  float clearcoatRoughness;
  // 38
  int  clearcoatTexture;
  int  clearcoatRoughnessTexture;
  uint sheen;
  int  occlusionTexture;
  float occlusionTextureStrength;
  int  _pad1;
  // 42
};

struct MaterialInState //vk_raytrace里的material. same
{
  vec3  albedo;
  float specular;
  vec3  emission;
  float anisotropy;
  float metallic;
  float roughness;
  float subsurface;
  float specularTint;
  float sheen;
  vec3  sheenTint;
  float clearcoat;
  float clearcoatRoughness;
  float transmission;
  float ior;
  vec3  attenuationColor;
  float attenuationDistance;

  //vec3  texIDs;
  // Roughness calculated from anisotropic
  float ax;
  float ay;
  // ----
  vec3  f0;
  float alpha;
  bool  unlit;
  bool  thinwalled;
};

struct ShadeState
{
  vec3 normal;
  vec3 geom_normal;
  vec3 position;
  vec2 text_coords[1];
  vec3 tangent_u[1];
  vec3 tangent_v[1];
  vec3 color;
  uint matIndex;
};

struct State //same
{
  int   depth;
  float eta;

  vec3 position;
  vec3 normal;
  vec3 ffnormal;
  vec3 tangent;
  vec3 bitangent;
  vec2 texCoord;

  bool isEmitter;
  bool specularBounce;
  bool isSubsurface;

  uint     matID;
  MaterialInState mat;
};
