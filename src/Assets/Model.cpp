#include "Model.hpp"
#include "CornellBox.hpp"
#include "Procedural.hpp"
#include "Sphere.hpp"
#include "Utilities/Exception.hpp"
#include "Utilities/Console.hpp"
// #include "AccessorData.hpp"
#include "boundingbox.hpp"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtx/hash.hpp>

#include <tiny_obj_loader.h>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <unordered_map>
#include <vector>
#include <set>

using namespace glm;

namespace std
{
	template<> struct hash<Assets::Vertex> final
	{
		size_t operator()(Assets::Vertex const& vertex) const noexcept
		{
			return
				Combine(hash<vec3>()(vertex.Position),
					Combine(hash<vec3>()(vertex.Normal),
						Combine(hash<vec2>()(vertex.TexCoord),
							hash<int>()(vertex.MaterialIndex))));
		}

	private:

		static size_t Combine(size_t hash0, size_t hash1)
		{
			return hash0 ^ (hash1 + 0x9e3779b9 + (hash0 << 6) + (hash0 >> 2));
		}
	};
}

namespace Assets {

Model Model::LoadModel(const std::string& filename)
{
	std::cout << "- loading '" << filename << "'... " << std::flush;

	const auto timer = std::chrono::high_resolution_clock::now();
	const std::string materialPath = std::filesystem::path(filename).parent_path().string();
	
	tinyobj::ObjReader objReader;
	
	if (!objReader.ParseFromFile(filename))
	{
		Throw(std::runtime_error("failed to load model '" + filename + "':\n" + objReader.Error()));
	}

	if (!objReader.Warning().empty())
	{
		Utilities::Console::Write(Utilities::Severity::Warning, [&objReader]()
		{
			std::cout << "\nWARNING: " << objReader.Warning() << std::flush;
		});
	}

	// Materials
	std::vector<Material> materials;

	for (const auto& material : objReader.GetMaterials())
	{
		Material m{};

		m.Diffuse = vec4(material.diffuse[0], material.diffuse[1], material.diffuse[2], 1.0);
		m.DiffuseTextureId = -1;

		materials.emplace_back(m);
	}

	if (materials.empty())
	{
		Material m{};

		m.Diffuse = vec4(0.7f, 0.7f, 0.7f, 1.0);
		m.DiffuseTextureId = -1;

		materials.emplace_back(m);
	}

	// Geometry
	const auto& objAttrib = objReader.GetAttrib();

	std::vector<Vertex> vertices;
	std::vector<uint32_t> indices;
	std::unordered_map<Vertex, uint32_t> uniqueVertices(objAttrib.vertices.size());
	size_t faceId = 0;

	for (const auto& shape : objReader.GetShapes())
	{
		const auto& mesh = shape.mesh;

		for (const auto& index : mesh.indices)
		{
			Vertex vertex = {};

			vertex.Position =
			{
				objAttrib.vertices[3 * index.vertex_index + 0],
				objAttrib.vertices[3 * index.vertex_index + 1],
				objAttrib.vertices[3 * index.vertex_index + 2],
			};

			if (!objAttrib.normals.empty())
			{
				vertex.Normal =
				{
					objAttrib.normals[3 * index.normal_index + 0],
					objAttrib.normals[3 * index.normal_index + 1],
					objAttrib.normals[3 * index.normal_index + 2]
				};
			}

			if (!objAttrib.texcoords.empty())
			{
				vertex.TexCoord =
				{
					objAttrib.texcoords[2 * index.texcoord_index + 0],
					1 - objAttrib.texcoords[2 * index.texcoord_index + 1]
				};
			}

			vertex.MaterialIndex = std::max(0, mesh.material_ids[faceId++ / 3]);

			if (uniqueVertices.count(vertex) == 0)
			{
				uniqueVertices[vertex] = static_cast<uint32_t>(vertices.size());
				vertices.push_back(vertex);
			}

			indices.push_back(uniqueVertices[vertex]);
		}
	}

	// If the model did not specify normals, then create smooth normals that conserve the same number of vertices.
	// Using flat normals would mean creating more vertices than we currently have, so for simplicity and better visuals we don't do it.
	// See https://stackoverflow.com/questions/12139840/obj-file-averaging-normals.
	if (objAttrib.normals.empty())
	{
		std::vector<vec3> normals(vertices.size());
		
		for (size_t i = 0; i < indices.size(); i += 3)
		{
			const auto normal = normalize(cross(
				vec3(vertices[indices[i + 1]].Position) - vec3(vertices[indices[i]].Position),
				vec3(vertices[indices[i + 2]].Position) - vec3(vertices[indices[i]].Position)));

			vertices[indices[i + 0]].Normal += normal;
			vertices[indices[i + 1]].Normal += normal;
			vertices[indices[i + 2]].Normal += normal;			
		}

		for (auto& vertex : vertices)
		{
			vertex.Normal = normalize(vertex.Normal);
		}
	}

	const auto elapsed = std::chrono::duration<float, std::chrono::seconds::period>(std::chrono::high_resolution_clock::now() - timer).count();

	std::cout << "(" << objAttrib.vertices.size() << " vertices, " << uniqueVertices.size() << " unique vertices, " << materials.size() << " materials) ";
	std::cout << elapsed << "s" << std::endl;

	return Model(std::move(vertices), std::move(indices), std::move(materials), nullptr);
}

Model Model::CreateCornellBox(const float scale)
{
	std::vector<Vertex> vertices;
	std::vector<uint32_t> indices;
	std::vector<Material> materials;

	CornellBox::Create(scale, vertices, indices, materials);

	return Model(
		std::move(vertices),
		std::move(indices),
		std::move(materials),
		nullptr
	);
}

Model Model::CreateBox(const vec3& p0, const vec3& p1, const Material& material)
{
	std::vector<Vertex> vertices = 
	{
		Vertex{vec3(p0.x, p0.y, p0.z), vec3(-1, 0, 0), vec2(0), 0},
		Vertex{vec3(p0.x, p0.y, p1.z), vec3(-1, 0, 0), vec2(0), 0},
		Vertex{vec3(p0.x, p1.y, p1.z), vec3(-1, 0, 0), vec2(0), 0},
		Vertex{vec3(p0.x, p1.y, p0.z), vec3(-1, 0, 0), vec2(0), 0},

		Vertex{vec3(p1.x, p0.y, p1.z), vec3(1, 0, 0), vec2(0), 0},
		Vertex{vec3(p1.x, p0.y, p0.z), vec3(1, 0, 0), vec2(0), 0},
		Vertex{vec3(p1.x, p1.y, p0.z), vec3(1, 0, 0), vec2(0), 0},
		Vertex{vec3(p1.x, p1.y, p1.z), vec3(1, 0, 0), vec2(0), 0},

		Vertex{vec3(p1.x, p0.y, p0.z), vec3(0, 0, -1), vec2(0), 0},
		Vertex{vec3(p0.x, p0.y, p0.z), vec3(0, 0, -1), vec2(0), 0},
		Vertex{vec3(p0.x, p1.y, p0.z), vec3(0, 0, -1), vec2(0), 0},
		Vertex{vec3(p1.x, p1.y, p0.z), vec3(0, 0, -1), vec2(0), 0},

		Vertex{vec3(p0.x, p0.y, p1.z), vec3(0, 0, 1), vec2(0), 0},
		Vertex{vec3(p1.x, p0.y, p1.z), vec3(0, 0, 1), vec2(0), 0},
		Vertex{vec3(p1.x, p1.y, p1.z), vec3(0, 0, 1), vec2(0), 0},
		Vertex{vec3(p0.x, p1.y, p1.z), vec3(0, 0, 1), vec2(0), 0},

		Vertex{vec3(p0.x, p0.y, p0.z), vec3(0, -1, 0), vec2(0), 0},
		Vertex{vec3(p1.x, p0.y, p0.z), vec3(0, -1, 0), vec2(0), 0},
		Vertex{vec3(p1.x, p0.y, p1.z), vec3(0, -1, 0), vec2(0), 0},
		Vertex{vec3(p0.x, p0.y, p1.z), vec3(0, -1, 0), vec2(0), 0},

		Vertex{vec3(p1.x, p1.y, p0.z), vec3(0, 1, 0), vec2(0), 0},
		Vertex{vec3(p0.x, p1.y, p0.z), vec3(0, 1, 0), vec2(0), 0},
		Vertex{vec3(p0.x, p1.y, p1.z), vec3(0, 1, 0), vec2(0), 0},
		Vertex{vec3(p1.x, p1.y, p1.z), vec3(0, 1, 0), vec2(0), 0},
	};

	std::vector<uint32_t> indices =
	{
		0, 1, 2, 0, 2, 3,
		4, 5, 6, 4, 6, 7,
		8, 9, 10, 8, 10, 11,
		12, 13, 14, 12, 14, 15,
		16, 17, 18, 16, 18, 19,
		20, 21, 22, 20, 22, 23
	};

	return Model(
		std::move(vertices),
		std::move(indices),
		std::vector<Material>{material},
		nullptr);
}

Model Model::CreateSphere(const vec3& center, float radius, const Material& material, const bool isProcedural)
{
	const int slices = 32;
	const int stacks = 16;
	
	std::vector<Vertex> vertices;
	std::vector<uint32_t> indices;

	const float pi = 3.14159265358979f;
	
	for (int j = 0; j <= stacks; ++j) 
	{
		const float j0 = pi * j / stacks;

		// Vertex
		const float v = radius * -std::sin(j0);
		const float z = radius * std::cos(j0);
		
		// Normals		
		const float n0 = -std::sin(j0);
		const float n1 = std::cos(j0);

		for (int i = 0; i <= slices; ++i) 
		{
			const float i0 = 2 * pi * i / slices;

			const vec3 position(
				center.x + v * std::sin(i0),
				center.y + z,
				center.z + v * std::cos(i0));
			
			const vec3 normal(
				n0 * std::sin(i0),
				n1,
				n0 * std::cos(i0));

			const vec2 texCoord(
				static_cast<float>(i) / slices,
				static_cast<float>(j) / stacks);

			vertices.push_back(Vertex{ position, normal, texCoord, 0 });
		}
	}

	for (int j = 0; j < stacks; ++j)
	{
		for (int i = 0; i < slices; ++i)
		{
			const auto j0 = (j + 0) * (slices + 1);
			const auto j1 = (j + 1) * (slices + 1);
			const auto i0 = i + 0;
			const auto i1 = i + 1;
			
			indices.push_back(j0 + i0);
			indices.push_back(j1 + i0);
			indices.push_back(j1 + i1);
			
			indices.push_back(j0 + i0);
			indices.push_back(j1 + i1);
			indices.push_back(j0 + i1);
		}
	}

	return Model(
		std::move(vertices),
		std::move(indices),
		std::vector<Material>{material},
		isProcedural ? new Sphere(center, radius) : nullptr);
}

void Model::SetMaterial(const Material& material)
{
	if (materials_.size() != 1)
	{
		Throw(std::runtime_error("cannot change material on a multi-material model"));
	}

	materials_[0] = material;
}

void Model::Transform(const mat4& transform)
{
	const auto transformIT = inverseTranspose(transform);

	for (auto& vertex : vertices_)
	{
		vertex.Position = transform * vec4(vertex.Position, 1);
		vertex.Normal = transformIT * vec4(vertex.Normal, 0);
	}
}

Model::Model(std::vector<Vertex>&& vertices, std::vector<uint32_t>&& indices, std::vector<Material>&& materials, const class Procedural* procedural) :
	vertices_(std::move(vertices)), 
	indices_(std::move(indices)),
	materials_(std::move(materials)),
	procedural_(procedural)
{
}

std::vector<std::string> split(std::string &s){
    std::istringstream iss(s);
    std::vector<std::string> strs;

    std::string temp;
    while(getline(iss, temp, '/')){
        strs.push_back(move(temp));
    }
    return strs;
}

VkFilter getVkFilterMode(int32_t filterMode){
    switch (filterMode){
        case 9728:
            return VK_FILTER_NEAREST; // NEAREST
        case 9729:
            return VK_FILTER_LINEAR;  // LINEAR
        case 9984:
            return VK_FILTER_NEAREST;  // NEAREST_MIPMAP_NEAREST
        case 9985:
            return VK_FILTER_LINEAR;  // LINEAR_MIPMAP_NEAREST
        case 9986:
            return VK_FILTER_NEAREST;  // NEAREST_MIPMAP_LINEAR
        case 9987:
            return VK_FILTER_LINEAR;  // LINEAR_MIPMAP_LINEAR
        default:
			// glTF defaults (when unspecified): LINEAR / LINEAR_MIPMAP_LINEAR.
			return VK_FILTER_LINEAR;
    }
}

VkSamplerAddressMode getVkWrapMode(int32_t wrapMode){
    switch(wrapMode){
        case 33071:
            return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        case 33648:
            return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
        case 10497:
            return VK_SAMPLER_ADDRESS_MODE_REPEAT;
		default:
			return VK_SAMPLER_ADDRESS_MODE_REPEAT;
    }
}

std::tuple<std::vector<Model>, std::vector<Gltf::RST>, std::vector<Gltf::Texture>, std::vector<GltfMaterial>> Model::LoadGltfScene(const std::string& filename, Dimensions &sceneDimension)
{
	std::tuple<std::vector<Model>, std::vector<Gltf::RST>, std::vector<Gltf::Texture>, std::vector<GltfMaterial>> result;
	std::vector<Model> models;
	std::vector<Gltf::RST> rsts;
	std::vector<Gltf::Texture> texs;
	std::vector<GltfMaterial> gltfMaterials;

	std::vector<Gltf::Mesh> meshes;
	std::vector<Vertex> vertices;
	std::vector<uint32_t> indices;
	std::vector<Material> materials;

	LoadGltfModel(filename, meshes, texs, gltfMaterials);

	for(auto &mesh : meshes){
		vertices = mesh.mVertices;
		indices = mesh.mIndices;
		int materialIndex = vertices[0].MaterialIndex;
		
		if(gltfMaterials[materialIndex].emissiveFactor != vec3(0) && gltfMaterials[materialIndex].baseColorTexture == -1){
			materials.push_back(Material::DiffuseLight(gltfMaterials[materialIndex].emissiveFactor, gltfMaterials[materialIndex].emissiveTexture));
		}
		else{
			materials.push_back(Material::Lambertian(vec3(gltfMaterials[materialIndex].baseColorFactor.r, gltfMaterials[materialIndex].baseColorFactor.g, gltfMaterials[materialIndex].baseColorFactor.b), gltfMaterials[materialIndex].baseColorTexture));
		}
		models.push_back(Model(std::move(vertices),std::move(indices),std::move(materials), nullptr));

		Gltf::RST temprst = {
			mesh.mScale,
			mesh.mTranslation,
			mesh.mRotation
		};
		rsts.push_back(temprst);
	}
	
	nvh::Bbox sceneBox;
	for(auto &mesh : meshes){
		Gltf::Mesh primitiveMesh = mesh;
		nvh::Bbox box(primitiveMesh.posMin, primitiveMesh.posMax);
		box = box.transform(primitiveMesh.matrix);
		sceneBox.insert(box);
	}
	if(sceneBox.isEmpty() || !sceneBox.isVolume()){
		sceneBox.insert({-1.0f,-1.0f,-1.0f});
		sceneBox.insert({1.0f,1.0f,1.0f});
	}

	sceneDimension.Min = sceneBox.min();
	sceneDimension.Max = sceneBox.max();
	sceneDimension.Size = sceneBox.extents();
	sceneDimension.Center = sceneBox.center();
	sceneDimension.Radius = sceneBox.radius();

	result = make_tuple(models, rsts, texs, gltfMaterials);

	return result;
}

glm::mat4 getLocalMatrix(const tinygltf::Node& inputNode){
    glm::vec3 translation{};
    glm::vec3 scale{1.0f};
    glm::quat rotation{};
    glm::mat4 matrix{1};

    if(inputNode.translation.size() == 3){
        translation = glm::make_vec3(inputNode.translation.data());
    }
    if(inputNode.rotation.size() == 4){
        glm::quat q = glm::make_quat(inputNode.rotation.data());
        rotation = glm::mat4(q);
    }
    if(inputNode.scale.size() == 3){
        scale = glm::make_vec3(inputNode.scale.data());
    }
    if(inputNode.matrix.size() == 16){
        matrix = glm::make_mat4x4(inputNode.matrix.data());
    }

    matrix = glm::translate(matrix, glm::vec3(translation));
    glm::quat q = glm::quat(rotation);
    matrix *= glm::mat4(q);
    matrix = glm::scale(matrix, glm::vec3(scale));

    return matrix;
}

void Model::processNode(const tinygltf::Model &tmodel, int nodeIdx, const glm::mat4& parentMatrix, std::map<int,glm::mat4>& meshMatrix){
    const auto& tnode = tmodel.nodes[nodeIdx];
    glm::mat4 matrix = getLocalMatrix(tnode);
    glm::mat4 worldMatrix = parentMatrix * matrix;

    if(tnode.mesh > -1){
        meshMatrix.insert({tnode.mesh, worldMatrix});
    }

    for(auto child : tnode.children){
        processNode(tmodel, child, worldMatrix, meshMatrix);
    }

}

void Model::importRST(Gltf::Mesh& primMeshes, const tinygltf::Node& node){
    if(!node.rotation.empty()){
        primMeshes.mRotation.x = node.rotation[0];
        primMeshes.mRotation.y = node.rotation[1];
        primMeshes.mRotation.z = node.rotation[2];
        primMeshes.mRotation.w = node.rotation[3];
    }
    else{
        primMeshes.mRotation.x = 1;
        primMeshes.mRotation.y = 0;
        primMeshes.mRotation.z = 0;
        primMeshes.mRotation.w = 1;
    }

    if(!node.scale.empty()){
        primMeshes.mScale.x = node.scale[0];
        primMeshes.mScale.y = node.scale[1];
        primMeshes.mScale.z = node.scale[2];
    }
    else{
        primMeshes.mScale.x = 1;
        primMeshes.mScale.y = 1;
        primMeshes.mScale.z = 1;
    }

    if(!node.translation.empty()){
        primMeshes.mTranslation.x = node.translation[0];
        primMeshes.mTranslation.y = node.translation[1];
        primMeshes.mTranslation.z = node.translation[2];
    }
    else{
        primMeshes.mTranslation.x = 0;
        primMeshes.mTranslation.y = 0;
        primMeshes.mTranslation.z = 0;
    }
}

void createTangents(Gltf::Mesh& resultMesh)
{

    // #TODO - Should calculate tangents using default MikkTSpace algorithms
    // See: https://github.com/mmikk/MikkTSpace

    int vertexCount = resultMesh.mVertices.size();
    std::vector<glm::vec3> tangent(vertexCount);
    std::vector<glm::vec3> bitangent(vertexCount);

    // Current implementation
    // http://foundationsofgameenginedev.com/FGED2-sample.pdf
    int indexCount = resultMesh.mIndices.size();
    for(size_t i = 0; i < indexCount; i += 3)
    {
        // local index
        uint32_t i0 = resultMesh.mIndices[i + 0];
        uint32_t i1 = resultMesh.mIndices[i + 1];
        uint32_t i2 = resultMesh.mIndices[i + 2];
        assert(i0 < vertexCount);
        assert(i1 < vertexCount);
        assert(i2 < vertexCount);


        // // global index
        // uint32_t gi0 = i0 + resultMesh.vertexOffset;
        // uint32_t gi1 = i1 + resultMesh.vertexOffset;
        // uint32_t gi2 = i2 + resultMesh.vertexOffset;

        const auto& p0 = resultMesh.mVertices[i0].Position;
        const auto& p1 = resultMesh.mVertices[i1].Position;
        const auto& p2 = resultMesh.mVertices[i2].Position;

        const auto& uv0 = resultMesh.mVertices[i0].TexCoord;
        const auto& uv1 = resultMesh.mVertices[i1].TexCoord;
        const auto& uv2 = resultMesh.mVertices[i2].TexCoord;

        glm::vec3 e1 = p1 - p0;
        glm::vec3 e2 = p2 - p0;

        glm::vec2 duvE1 = uv1 - uv0;
        glm::vec2 duvE2 = uv2 - uv0;

        float r = 1.0F;
        float a = duvE1.x * duvE2.y - duvE2.x * duvE1.y;
        if(fabs(a) > 0)  // Catch degenerated UV
        {
        r = 1.0f / a;
        }

        glm::vec3 t = (e1 * duvE2.y - e2 * duvE1.y) * r;
        glm::vec3 b = (e2 * duvE1.x - e1 * duvE2.x) * r;


        tangent[i0] += t;
        tangent[i1] += t;
        tangent[i2] += t;

        bitangent[i0] += b;
        bitangent[i1] += b;
        bitangent[i2] += b;
    }

    for(uint32_t a = 0; a < vertexCount; a++)
    {
        const auto& t = tangent[a];
        const auto& b = bitangent[a];
        const auto& n = resultMesh.mVertices[a].Normal;

        // Gram-Schmidt orthogonalize
        glm::vec3 otangent = glm::normalize(t - (glm::dot(n, t) * n));

        // In case the tangent is invalid
        if(otangent == glm::vec3(0, 0, 0))
        {
            // otangent = glm::vec3(makeFastTangent(n));
            if(abs(n.x) > abs(n.y)){
                otangent = glm::vec3(n.z, 0, -n.x) / sqrt(n.x*n.x + n.z*n.z);
            }
            else{
                otangent = glm::vec3(n.z, -n.z, n.y) / sqrt(n.y*n.y + n.z*n.z);
            }
        }

        // Calculate handedness (glTF tangent space expects +1 for a right-handed TBN basis).
        // If cross(N, T) points opposite to B, the basis is left-handed and we store -1.
        const float handedness = (glm::dot(glm::cross(n, otangent), b) < 0.0F) ? -1.0F : 1.0F;
        resultMesh.mVertices[a].Tangent = glm::vec3(otangent.x, otangent.y, otangent.z);
        {
            auto& uv = resultMesh.mVertices[a].TexCoord;
            uint32_t bits = 0;
            static_assert(sizeof(bits) == sizeof(uv.y), "float size mismatch");
            std::memcpy(&bits, &uv.y, sizeof(bits));
            bits = (bits & ~1u) | (handedness > 0.0F ? 1u : 0u);
            std::memcpy(&uv.y, &bits, sizeof(bits));
        }
    }
}


void Model::importMaterial(std::vector<GltfMaterial> &gltfMats, int materialIndex, const tinygltf::Material &material, const tinygltf::Model &data){

    GltfMaterial gmat;
    // gmat.tmaterial = &tmat;  // Reference

    // gmat.alphaCutoff              = static_cast<float>(tmat.alphaCutoff);
    // gmat.alphaMode                = tmat.alphaMode == "MASK" ? 1 : (tmat.alphaMode == "BLEND" ? 2 : 0);
    gmat.doubleSided              = material.doubleSided ? 1 : 0;
    gmat.emissiveFactor           = material.emissiveFactor.size() == 3 ?
                                        glm::vec3(material.emissiveFactor[0], material.emissiveFactor[1], material.emissiveFactor[2]) :
                                        glm::vec3(0.f);
    if(material.emissiveTexture.index < 0){
        gmat.emissiveTexture = -1;
    }  
    else{
        gmat.emissiveTexture = data.textures[material.emissiveTexture.index].source;
    }   
    
    auto& tpbr = material.pbrMetallicRoughness;
    gmat.baseColorFactor =
        glm::vec4(tpbr.baseColorFactor[0], tpbr.baseColorFactor[1], tpbr.baseColorFactor[2], tpbr.baseColorFactor[3]);
    if(tpbr.baseColorTexture.index < 0){
        gmat.baseColorTexture = -1;
    }
    else{
        gmat.baseColorTexture = data.textures[tpbr.baseColorTexture.index].source;
    }
    gmat.metallicFactor           = static_cast<float>(tpbr.metallicFactor);
    if (tpbr.metallicRoughnessTexture.index < 0) {
        gmat.metallicRoughnessTexture = -1;
    } else {
        gmat.metallicRoughnessTexture = data.textures[tpbr.metallicRoughnessTexture.index].source;
    }
    gmat.roughnessFactor          = static_cast<float>(tpbr.roughnessFactor);
    
    
    // gmat.emissiveTexture          = tmat.emissiveTexture.index;
    if (material.normalTexture.index < 0) {
        gmat.normalTexture = -1;
    } else {
        gmat.normalTexture = data.textures[material.normalTexture.index].source;
    }
    gmat.normalTextureScale       = static_cast<float>(material.normalTexture.scale);

    // Occlusion
    if (material.occlusionTexture.index < 0) {
        gmat.occlusionTexture = -1;
    } else {
        gmat.occlusionTexture = data.textures[material.occlusionTexture.index].source;
    }
    gmat.occlusionTextureStrength = static_cast<float>(material.occlusionTexture.strength);
    // gmat.occlusionTexture         = tmat.occlusionTexture.index;
    // gmat.occlusionTextureStrength = static_cast<float>(tmat.occlusionTexture.strength);

    // // PbrMetallicRoughness
    // auto& tpbr = tmat.pbrMetallicRoughness;
    // gmat.baseColorFactor =
    //     glm::vec4(tpbr.baseColorFactor[0], tpbr.baseColorFactor[1], tpbr.baseColorFactor[2], tpbr.baseColorFactor[3]);
    // gmat.baseColorTexture         = tpbr.baseColorTexture.index;
    // gmat.metallicFactor           = static_cast<float>(tpbr.metallicFactor);
    // gmat.metallicRoughnessTexture = tpbr.metallicRoughnessTexture.index;
    // gmat.roughnessFactor          = static_cast<float>(tpbr.roughnessFactor);

    // // Extensions
    // gmat.specular         = tinygltf::utils::getSpecular(tmat);
    // gmat.textureTransform = tinygltf::utils::getTextureTransform(tpbr.baseColorTexture);
    // gmat.unlit            = tinygltf::utils::getUnlit(tmat);
    // gmat.anisotropy       = tinygltf::utils::getAnisotropy(tmat);
    // gmat.clearcoat        = tinygltf::utils::getClearcoat(tmat);
    // gmat.sheen            = tinygltf::utils::getSheen(tmat);
    // gmat.transmission     = tinygltf::utils::getTransmission(tmat);
    // gmat.ior              = tinygltf::utils::getIor(tmat);
    // gmat.volume           = tinygltf::utils::getVolume(tmat);
    // gmat.displacement     = tinygltf::utils::getDisplacement(tmat);
    // gmat.emissiveStrength = tinygltf::utils::getEmissiveStrength(tmat);
    // gmat.emissiveFactor *= gmat.emissiveStrength.emissiveStrength;

    if (materialIndex >= 0 && static_cast<size_t>(materialIndex) < gltfMats.size()) {
        gltfMats[materialIndex] = gmat;
    }

}

void Model::LoadGltfModel(std::string fileName, std::vector<Gltf::Mesh> &meshes, std::vector<Gltf::Texture> &texs, std::vector<GltfMaterial> &gltfMats)
{
	std::pair<std::vector<Gltf::Mesh>,std::vector<Gltf::Texture>> result;
    int matId;
    tinygltf::TinyGLTF m_gltfContext;
    tinygltf::Model m_model = {};

    std::string error;
    std::string warning;
    std::string path = fileName;
	std::cout << "- loading '" << path << "'... " << std::endl;
    bool binary   = false;
    size_t extPos = path.rfind('.', path.length());
    if (extPos != std::string::npos)
    {
        binary = (path.substr(extPos + 1, path.length() - extPos) == "glb");
    }
    bool modelLoaded = binary ?
        m_gltfContext.LoadBinaryFromFile(&m_model, &error, &warning, path) :
        m_gltfContext.LoadASCIIFromFile(&m_model, &error, &warning, path);
    if (!modelLoaded)
    {
        Throw(std::runtime_error("Failed to load GLTF model!"));
    }
    // LoadGltfSamplers(scene);
    // LoadGltfTextures(scene);
    // LoadGltfMaterials(scene);
    // LoadGltfMeshes(scene);
    // LoadGltfRenderableNodes(scene);
    // scene->UpdateAABB();

    gltfMats.clear();
    gltfMats.resize(m_model.materials.size());
    //load texture 
    // auto fname = split(fileName)[0];
    // std::cout << " (textures at '" << fname << "') " << std::endl;
    for(int i = 0; i < m_model.images.size(); i++){
        Gltf::Texture temp;
        // temp.textureImage = fname + "/" + m_model.images[i].uri;
        temp.textureImage = m_model.images[i].uri;
        texs.push_back(temp);
    }
    for(int i = 0; i < m_model.textures.size(); i++){
        Gltf::TextureSampler textureSampler;
        if(m_model.textures[i].sampler == -1){
            // glTF defaults (when unspecified): LINEAR / LINEAR_MIPMAP_LINEAR.
            textureSampler.magFilter = VK_FILTER_LINEAR;
            textureSampler.minFilter = VK_FILTER_LINEAR;
            textureSampler.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
            textureSampler.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
            textureSampler.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        }
        else{
            textureSampler.magFilter = getVkFilterMode(m_model.samplers[m_model.textures[i].sampler].magFilter);
            textureSampler.minFilter = getVkFilterMode(m_model.samplers[m_model.textures[i].sampler].minFilter);
            textureSampler.addressModeU = getVkWrapMode(m_model.samplers[m_model.textures[i].sampler].wrapS);
            textureSampler.addressModeV = getVkWrapMode(m_model.samplers[m_model.textures[i].sampler].wrapT);
            // textureSampler.addressModeW = getVkWrapMode(m_model.samplers[m_model.textures[i].sampler].wrapR);
			textureSampler.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        }
        texs[m_model.textures[i].source].textureSampler = textureSampler;
    }
    
    const tinygltf::Scene &scene = m_model.scenes[0];
    std::map<int,glm::mat4> meshMatrix;

    for(size_t i = 0; i < scene.nodes.size(); i++){
        int nodeIdx = scene.nodes[i];
        processNode(m_model, nodeIdx, glm::mat4(1),meshMatrix);
    }
    
    std::cout << " (meshes: " << m_model.meshes.size() << ", materials: " << m_model.materials.size() << ", textures: " << m_model.textures.size() << ") " << std::endl;
    for(size_t idx = 0; idx < m_model.meshes.size(); idx++){
        const tinygltf::Mesh& mesh = m_model.meshes[idx];
        auto worldMatrix = meshMatrix[idx];
        const auto transformIT = glm::transpose(glm::inverse(worldMatrix));

        for(int j = 0; j < mesh.primitives.size();j++){
            Gltf::Mesh primMeshes;
            importRST(primMeshes, m_model.nodes[idx]);
            const tinygltf::Primitive& primitiveData = mesh.primitives[j];
            matId = primitiveData.material;
            const tinygltf::Accessor& indexAccessor = m_model.accessors[primitiveData.indices];
            AccessorData indexData(m_model, indexAccessor);

            switch(indexData.GetNbComponents()){
                case 2:
                    for(size_t i=0; i < indexAccessor.count; i++){
                        primMeshes.mIndices.push_back((unsigned int)*indexData.GetElement<unsigned short>(i));
                    }
                    break;
                case 4:
                    for(size_t i=0; i < indexAccessor.count; i++){
                        primMeshes.mIndices.push_back((unsigned int)*indexData.GetElement<unsigned int>(i));
                    }
                    break;
                default:
                    //error
                    break;
            }

            //get number of vertices
            size_t nVertices = 0;
            {
                auto& firstAttrib = *primitiveData.attributes.begin();
                const tinygltf::Accessor& accessor = m_model.accessors[firstAttrib.second];
                nVertices = accessor.count;

                for(auto& attrib : primitiveData.attributes){
                    const tinygltf::Accessor& attribAccessor = m_model.accessors[attrib.second];
                    assert(attribAccessor.count == nVertices);
                }
            }

            primMeshes.posMin = glm::vec3(std::numeric_limits<float>::max());
            primMeshes.posMax = glm::vec3(std::numeric_limits<float>::min());

            for(size_t i = 0; i<nVertices;i++){
                glm::vec3 pos(0);
                glm::vec3 normal(0);
                glm::vec2 textureCoordinate(0);
                glm::vec3 tangent(0);

                for(auto& attrib : primitiveData.attributes){
                    const tinygltf::Accessor& accessor = m_model.accessors[attrib.second];
                    AccessorData attribData(m_model, accessor);

                    if(attrib.first.compare("POSITION") == 0){
                        pos = *attribData.GetElement<glm::vec3>(i);
                        if(!accessor.minValues.empty()){
                            primMeshes.posMin = glm::vec3(accessor.minValues[0], accessor.minValues[1], accessor.minValues[2]);
                        }
                        else{
                            primMeshes.posMin[0] = max(primMeshes.posMin[0],pos[0]);
                            primMeshes.posMin[1] = max(primMeshes.posMin[1],pos[1]);
                            primMeshes.posMin[2] = max(primMeshes.posMin[2],pos[2]);
                        }
                        if(!accessor.maxValues.empty()){
                            primMeshes.posMax = glm::vec3(accessor.maxValues[0], accessor.maxValues[1], accessor.maxValues[2]);
                        }
                        else{
                            primMeshes.posMax[0] = max(primMeshes.posMax[0],pos[0]);
                            primMeshes.posMax[1] = max(primMeshes.posMax[1],pos[1]);
                            primMeshes.posMax[2] = max(primMeshes.posMax[2],pos[2]);
                        }

                        pos = worldMatrix * glm::vec4(pos, 1);
                    }
                    else if(attrib.first.compare("NORMAL") == 0){
                        normal = *attribData.GetElement<glm::vec3>(i);
                        normal = transformIT * glm::vec4(normal, 0);
                    }
                    else if(attrib.first.compare("TEXCOORD_0") == 0){
                        textureCoordinate = *attribData.GetElement<glm::vec2>(i);
                    }

                }
                primMeshes.mVertices.push_back({pos, normal, textureCoordinate, matId, tangent});
            }
            createTangents(primMeshes);

            const tinygltf::Material& material = m_model.materials[primitiveData.material];

            importMaterial(gltfMats, matId, material, m_model);
            primMeshes.matrix = worldMatrix;
            meshes.push_back(primMeshes);


        }

    }
}




AccessorData::AccessorData(const tinygltf::Model& model, const tinygltf::Accessor& accessor) 
    : accessor(accessor)
{
    const tinygltf::BufferView& bufferView = model.bufferViews[accessor.bufferView];
    const tinygltf::Buffer& buffer =  model.buffers[bufferView.buffer];
    bufferByte = &buffer.data[bufferView.byteOffset + accessor.byteOffset];
    nbComponents = DataTypeSize();
    totalSize = accessor.count * nbComponents;
    emptySpace = bufferView.byteStride == 0? 0 : bufferView.byteStride - nbComponents;
    nElements = accessor.count;
}

size_t AccessorData::GetNbComponents() const
{
    return nbComponents;
}

size_t AccessorData::DataTypeSize()
{
    uint32_t size = 0;

    switch(accessor.componentType){
        case TINYGLTF_COMPONENT_TYPE_BYTE:
        case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE:
            size = 1;
            break;
        case TINYGLTF_COMPONENT_TYPE_SHORT: 
        case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT:
            size = 2;
            break;
        case TINYGLTF_COMPONENT_TYPE_FLOAT:
        case TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT:
            size = 4;
            break;
    }

    switch (accessor.type){
        case TINYGLTF_TYPE_VEC2:
            return 2 * size;
            break;
        case TINYGLTF_TYPE_VEC3:
            return 3 * size;
            break;
        case TINYGLTF_TYPE_VEC4:
            return 4 * size;
            break;
        case TINYGLTF_TYPE_MAT2:
            return 4 * size;
            break;
        case TINYGLTF_TYPE_MAT3:
            return 9 * size;
            break;
        case TINYGLTF_TYPE_MAT4:
            return 16 * size;
            break;
        case TINYGLTF_TYPE_SCALAR:
            return size;
            break;
    }
    return 0;
}

}
