#version 460
#extension GL_EXT_nonuniform_qualifier : require
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_ray_tracing : require
#extension GL_EXT_debug_printf : enable
#include "Material.glsl"
#include "RayPayload.glsl"

//layout(binding = 4) readonly buffer VertexArray { float Vertices[]; };
//layout(binding = 5) readonly buffer IndexArray { uint Indices[]; };
//layout(binding = 6) readonly buffer MaterialArray { Material[] Materials; };
//layout(binding = 7) readonly buffer OffsetArray { uvec2[] Offsets; };
//layout(binding = 8) uniform sampler2D[] TextureSamplers;

//#include "Scatter.glsl"
//#include "Vertex.glsl"

hitAttributeEXT vec2 HitAttributes;
//rayPayloadInEXT RayPayload Ray;

// layout(location = 0) rayPayloadInEXT mat4x4 raymat;
layout(location = 0) rayPayloadInEXT RayPayload Ray;




vec2 Mix(vec2 a, vec2 b, vec2 c, vec3 barycentrics)
{
	return a * barycentrics.x + b * barycentrics.y + c * barycentrics.z;
}

vec3 Mix(vec3 a, vec3 b, vec3 c, vec3 barycentrics) 
{
    return a * barycentrics.x + b * barycentrics.y + c * barycentrics.z;
}

void main()
{
	// Get the material.
	//const uvec2 offsets = Offsets[gl_InstanceCustomIndexEXT];
	//const uint indexOffset = offsets.x;
	//const uint vertexOffset = offsets.y;
	//const Vertex v0 = UnpackVertex(vertexOffset + Indices[indexOffset + gl_PrimitiveID * 3 + 0]);
	//const Vertex v1 = UnpackVertex(vertexOffset + Indices[indexOffset + gl_PrimitiveID * 3 + 1]);
	//const Vertex v2 = UnpackVertex(vertexOffset + Indices[indexOffset + gl_PrimitiveID * 3 + 2]);
	//const Material material = Materials[v0.MaterialIndex];

	// Compute the ray hit point properties.
	//const vec3 barycentrics = vec3(1.0 - HitAttributes.x - HitAttributes.y, HitAttributes.x, HitAttributes.y);
	//const vec3 normal = normalize(Mix(v0.Normal, v1.Normal, v2.Normal, barycentrics));
	//const vec2 texCoord = Mix(v0.TexCoord, v1.TexCoord, v2.TexCoord, barycentrics);

	//Ray = Scatter(material, gl_WorldRayDirectionEXT, normal, texCoord, gl_HitTEXT, Ray.RandomSeed);

	// raymat[0][0] = gl_HitTEXT;
	// raymat[0][1] = gl_PrimitiveID;
	// raymat[0][2] = gl_InstanceCustomIndexEXT;
	// raymat[0][3] = HitAttributes.x;

	// raymat[1][0] = HitAttributes.y;
	// raymat[1][1] = gl_ObjectToWorldEXT[0][0];
	// raymat[1][2] = gl_ObjectToWorldEXT[0][2];
	// raymat[1][3] = gl_ObjectToWorldEXT[1][1];

	// raymat[2][0] = gl_ObjectToWorldEXT[2][0];
	// raymat[2][1] = gl_ObjectToWorldEXT[2][2];
	// raymat[2][2] = gl_WorldToObjectEXT[0][0];
	// raymat[2][3] = gl_WorldToObjectEXT[0][2];

	// raymat[3][0] = gl_WorldToObjectEXT[1][1];
	// raymat[3][1] = gl_WorldToObjectEXT[2][0];
	// raymat[3][2] = gl_WorldToObjectEXT[2][2];
	
	// //等于下面的意思

	// //写入prd类似的一个结构体中
	// prd.hitT                = gl_HitTEXT;
	// prd.primitiveID         = gl_PrimitiveID;
	// //prd.instanceID          = gl_InstanceID;
	// prd.instanceCustomIndex = gl_InstanceCustomIndexEXT;
	// //prd.baryCoord           = bary;
	// prd.objectToWorld       = gl_ObjectToWorldEXT;
	// prd.worldToObject       = gl_WorldToObjectEXT;
	// prd.HitAttributes       = HitAttributes;

	Ray.hitT                = gl_HitTEXT;
	Ray.primitiveID         = gl_PrimitiveID;
	Ray.instanceCustomIndex = gl_InstanceCustomIndexEXT;
	Ray.objectToWorld       = gl_ObjectToWorldEXT;
	Ray.worldToObject       = gl_WorldToObjectEXT;
	Ray.hitAttributes       = HitAttributes;
}
