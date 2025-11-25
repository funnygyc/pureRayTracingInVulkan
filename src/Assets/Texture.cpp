#include "Texture.hpp"
#include "../Utilities/StbImage.hpp"
#include "../Utilities/Exception.hpp"
#include <chrono>
#include <iostream>

namespace Assets {

Texture Texture::LoadTexture(const std::string& filename, const Vulkan::SamplerConfig& samplerConfig)
{
	std::cout << "- loading '" << filename << "'... " << std::flush;
	const auto timer = std::chrono::high_resolution_clock::now();

	// Load the texture in normal host memory.
	int width, height, channels;
	const auto pixels = stbi_load(filename.c_str(), &width, &height, &channels, STBI_rgb_alpha);

	if (!pixels)
	{
		Throw(std::runtime_error("failed to load texture image '" + filename + "'"));
	}

	const auto elapsed = std::chrono::duration<float, std::chrono::seconds::period>(std::chrono::high_resolution_clock::now() - timer).count();
	std::cout << "(" << width << " x " << height << " x " << channels << ") ";
	std::cout << elapsed << "s" << std::endl;

	// return Texture(width, height, channels, pixels);
	// configure samplerConfig
	Texture texture(width, height, channels, pixels);
	texture.samplerConfig_.MagFilter = samplerConfig.MagFilter;
	texture.samplerConfig_.MinFilter = samplerConfig.MinFilter;
	texture.samplerConfig_.AddressModeU = samplerConfig.AddressModeU;
	texture.samplerConfig_.AddressModeV = samplerConfig.AddressModeV;
	texture.samplerConfig_.AddressModeW = samplerConfig.AddressModeW;
	return texture;
}

Texture::Texture(int width, int height, int channels, unsigned char* const pixels) :
	width_(width),
	height_(height),
	channels_(channels),
	pixels_(pixels, stbi_image_free)
{
}
	
}
