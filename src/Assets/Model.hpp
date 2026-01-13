#pragma once

#include "Material.hpp"
#include "Procedural.hpp"
#include "Vertex.hpp"
#include <memory>
#include <string>
#include <vector>
#include "Texture.hpp"

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <tiny_gltf.h>

namespace Assets
{
	namespace Gltf
	{

		struct RST
		{
			glm::vec3 Scale{1.f, 1.f, 1.f};
			glm::vec3 Translation{0.f, 0.f, 0.f};
			glm::quat Rotation{1.f, 0.f, 0.f, 0.f};
		};
		
		struct TextureSampler
		{
			VkFilter magFilter{VK_FILTER_LINEAR};
			VkFilter minFilter{VK_FILTER_LINEAR};
			VkSamplerAddressMode addressModeU{VK_SAMPLER_ADDRESS_MODE_REPEAT};
			VkSamplerAddressMode addressModeV{VK_SAMPLER_ADDRESS_MODE_REPEAT};
			VkSamplerAddressMode addressModeW{VK_SAMPLER_ADDRESS_MODE_REPEAT};
		};
		
		struct Texture
		{
			std::string textureImage;
			TextureSampler textureSampler;
		};

		struct Primitive
		{
			uint32_t firstIndex{0};
			uint32_t indexCount{0};
			uint32_t materialIndex{0};
		};

		struct Mesh
		{
			std::vector<Primitive> primitives;
			glm::mat4 matrix{1.f};
			glm::vec3 mScale{1.f, 1.f, 1.f};
			glm::vec3 mTranslation{1.f, 1.f, 1.f};
			glm::quat mRotation{1.f, 0.f, 0.f, 0.f};
			std::vector<Assets::Vertex> mVertices;
			std::vector<uint32_t> mIndices;

			glm::vec3   posMin{0, 0, 0};
			glm::vec3   posMax{0, 0, 0};
			std::string name;

		};

		struct Node
		{
			Node *parent{nullptr};
			std::vector<Node *> children;
			uint32_t meshIndex{0};
			std::string name;
			glm::mat4 matrix{1.f};
			glm::mat4 mRotation{1.f};
			glm::mat4 mScale{1.f};
			glm::mat4 mTranslation{1.f};
			Mesh mesh;
			int32_t skinIndex{-1};
		};
	};
	struct Dimensions
	{
		glm::vec3 Min{0.f, 0.f, 0.f};
		glm::vec3 Max{0.f, 0.f, 0.f};
		glm::vec3 Size{0.f, 0.f, 0.f};
		glm::vec3 Center{0.f, 0.f, 0.f};
		float Radius{0.f};
	};
	class Model final
	{
	public:

		static Model LoadModel(const std::string& filename);
		static Model CreateCornellBox(const float scale);
		static Model CreateBox(const glm::vec3& p0, const glm::vec3& p1, const Material& material);
		static Model CreateSphere(const glm::vec3& center, float radius, const Material& material, bool isProcedural);
		static std::tuple<std::vector<Model>, std::vector<Gltf::RST>, std::vector<Gltf::Texture>, std::vector<GltfMaterial>> LoadGltfScene(const std::string& filename, Dimensions &sceneDimension);

		static void LoadGltfModel(std::string filename, std::vector<Gltf::Mesh> &meshes, std::vector<Gltf::Texture> &texs, std::vector<GltfMaterial> &gltfMats);
		static void processNode(const tinygltf::Model &tmodel, int nodeIdx, const glm::mat4& parentMatrix, std::map<int,glm::mat4>&meshmatrix);
		static void importRST(Gltf::Mesh& primMeshes, const tinygltf::Node& node);
		static void importMaterial(std::vector<GltfMaterial> &gltfMats, int materialIndex, const tinygltf::Material &material, const tinygltf::Model &data);

		Model& operator = (const Model&) = delete;
		Model& operator = (Model&&) = delete;

		Model() = default;
		Model(const Model&) = default;
		Model(Model&&) = default;
		~Model() = default;

		void SetMaterial(const Material& material);
		void Transform(const glm::mat4& transform);

		const std::vector<Vertex>& Vertices() const { return vertices_; }
		const std::vector<uint32_t>& Indices() const { return indices_; }
		const std::vector<Material>& Materials() const { return materials_; }

		const class Procedural* Procedural() const { return procedural_.get(); }

		uint32_t NumberOfVertices() const { return static_cast<uint32_t>(vertices_.size()); }
		uint32_t NumberOfIndices() const { return static_cast<uint32_t>(indices_.size()); }
		uint32_t NumberOfMaterials() const { return static_cast<uint32_t>(materials_.size()); }

	private:

		Model(std::vector<Vertex>&& vertices, std::vector<uint32_t>&& indices, std::vector<Material>&& materials, const class Procedural* procedural);

		std::vector<Vertex> vertices_;
		std::vector<uint32_t> indices_;
		std::vector<Material> materials_;
		std::shared_ptr<const class Procedural> procedural_;
	};


	class AccessorData{
	public:
		AccessorData(const tinygltf::Model& model, const tinygltf::Accessor& accessor);
		template<typename T> const T* GetElement(size_t index){
			assert(bufferByte != nullptr);
			assert(sizeof(T) == nbComponents);
			assert(index < nElements);
			return reinterpret_cast<const T*>(reinterpret_cast<size_t>(bufferByte) + index*emptySpace + index * nbComponents);
		}
		size_t GetNbComponents() const;


	private:
		size_t DataTypeSize();
		const tinygltf::Accessor& accessor;
		const unsigned char* bufferByte;
		size_t nbComponents;
		size_t totalSize;
		size_t emptySpace;
		size_t nElements;

	};
}
