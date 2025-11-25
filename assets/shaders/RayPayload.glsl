
struct RayPayloadOld
{
	vec4 ColorAndDistance; // rgb + t
	vec4 ScatterDirection; // xyz + w (is scatter needed)
	uint RandomSeed;
};

struct RayPayload
{
	// vec4 ColorAndDistance; // rgb + t
	// vec4 ScatterDirection; // xyz + w (is scatter needed)
	uint RandomSeed;
	// uint   seed;
	float  hitT;
	int    primitiveID;
	// int    instanceID;
	int    instanceCustomIndex;
	vec2 hitAttributes;
	// vec2   baryCoord;
	mat4x3 objectToWorld;
	mat4x3 worldToObject;
	
};
