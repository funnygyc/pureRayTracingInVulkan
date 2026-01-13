#pragma once

#include <glm/glm.hpp>

namespace Assets
{

	struct alignas(16) Material final
	{
		static Material Lambertian(const glm::vec3& diffuse, const int32_t textureId = -1)
		{
			return Material{ glm::vec4(diffuse, 1), textureId, 0.0f, 0.0f, Enum::Lambertian };
		}

		static Material Metallic(const glm::vec3& diffuse, const float fuzziness, const int32_t textureId = -1)
		{
			return Material{ glm::vec4(diffuse, 1), textureId, fuzziness, 0.0f, Enum::Metallic };
		}

		static Material Dielectric(const float refractionIndex, const int32_t textureId = -1)
		{
			return Material{ glm::vec4(0.7f, 0.7f, 1.0f, 1), textureId,  0.0f, refractionIndex, Enum::Dielectric };
		}

		static Material Isotropic(const glm::vec3& diffuse, const int32_t textureId = -1)
		{
			return Material{ glm::vec4(diffuse, 1), textureId, 0.0f, 0.0f, Enum::Isotropic };
		}

		static Material DiffuseLight(const glm::vec3& diffuse, const int32_t textureId = -1)
		{
			return Material{ glm::vec4(diffuse, 1), textureId, 0.0f, 0.0f, Enum::DiffuseLight };
		}

		enum class Enum : uint32_t
		{
			Lambertian = 0,
			Metallic = 1,
			Dielectric = 2,
			Isotropic = 3,
			DiffuseLight = 4
		};

		// Note: vec3 and vec4 gets aligned on 16 bytes in Vulkan shaders. 

		// Base material
		glm::vec4 Diffuse;
		int32_t DiffuseTextureId;

		// Metal fuzziness
		float Fuzziness;

		// Dielectric refraction index
		float RefractionIndex;

		// Which material are we dealing with
		Enum MaterialModel;
	};

	struct GltfShadeMaterial
	{
	alignas(16) glm::vec4 pbrBaseColorFactor{1.f, 1.f, 1.f, 1.f};
	int32_t   pbrBaseColorTexture{-1};
	float     pbrMetallicFactor{1.f};
	float     pbrRoughnessFactor{1.f};
	int32_t   pbrMetallicRoughnessTexture{-1};
	int32_t   emissiveTexture{-1};
	int32_t   _pad0{0};
	alignas(16) glm::vec4 emissiveFactor{0.f, 0.f, 0.f, 0.f};
	int32_t   doubleSided{0};
	int32_t   normalTexture{-1};
	float     normalTextureScale{1.f};
	int32_t   _pad1{0};
	alignas(16) glm::mat4 uvTransform{1.0f};
	int32_t   unlit{0};
	float     transmissionFactor{0.f};
	int32_t   transmissionTexture{-1};
	float     ior{1.5f};
	alignas(16) glm::vec4 anisotropyDirection{0.f, 0.f, 0.f, 0.f};
	float     anisotropy{0.f};
	alignas(16) glm::vec4 attenuationColor{1.f, 1.f, 1.f, 0.f};
	float     thicknessFactor{0.f};
	int32_t   thicknessTexture{-1};
	float     attenuationDistance{0.f};
	float     clearcoatFactor{0.f};
	float     clearcoatRoughness{0.f};
	int32_t   clearcoatTexture{-1};
	int32_t   clearcoatRoughnessTexture{-1};
	uint32_t  sheen{0};
	int32_t   occlusionTexture{-1};
	float     occlusionTextureStrength{1.f};
	int32_t   _pad2{0};
	};

	// https://github.com/KhronosGroup/glTF/blob/master/specification/2.0/README.md#reference-material
	struct GltfMaterial
	{
	// pbrMetallicRoughness
	glm::vec4 baseColorFactor{1.f, 1.f, 1.f, 1.f};
	int       baseColorTexture{-1};
	float     metallicFactor{1.f};
	float     roughnessFactor{1.f};
	int       metallicRoughnessTexture{-1};

	int       emissiveTexture{-1};
	glm::vec3 emissiveFactor{0, 0, 0};
	// int       alphaMode{0};
	// float     alphaCutoff{0.5f};
	int       doubleSided{0};

	int   normalTexture{-1};
	float normalTextureScale{1.f};
	float ior{1.5f};
	int   occlusionTexture{-1};
	float occlusionTextureStrength{1.f};

	// // Extensions
	// KHR_materials_specular          specular;
	// KHR_texture_transform           textureTransform;
	// KHR_materials_clearcoat         clearcoat;
	// KHR_materials_sheen             sheen;
	// KHR_materials_transmission      transmission;
	// KHR_materials_unlit             unlit;
	// KHR_materials_anisotropy        anisotropy;
	// KHR_materials_ior               ior;
	// KHR_materials_volume            volume;
	// KHR_materials_displacement      displacement;
	// KHR_materials_emissive_strength emissiveStrength;

	// // Tiny Reference
	// const tinygltf::Material* tmaterial{nullptr};
	};

}
