#pragma once

#include <memory>
#include <string>
#include <utility>
#include <glm/glm.hpp>

#include "WorldspaceMaterial.h"
#include "core/rendering/texture/Texture.h"
#include "core/asset_management/FileReader.h"
#include "core/FallBacks.h"

class UnlitMaterial : public WorldspaceMaterial {
public:
	Texture* texture = nullptr;
	glm::vec4 baseColor = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);

	explicit UnlitMaterial(std::shared_ptr<Shader> shader = nullptr)
		: WorldspaceMaterial(std::move(shader))
	{
		if (!this->shader)
		{
			this->shader = GetDefaultShader();
		}
	}

	~UnlitMaterial() override = default;

	using WorldspaceMaterial::ApplyMaterial;

	bool IsTransparent() const override { return baseColor.a < 0.999f; }

	void ApplyMaterial(
		const Transform* transform,
		const Transform* cameraTransform,
		const glm::mat4& viewProj,
		const std::vector<Light*>& lights
	) override
	{
		if (!SetupCoreUniforms(transform, cameraTransform, viewProj)) return;

		const bool hasTexture = texture && texture->IsValid();
		if (hasTexture)
		{
			texture->Bind(0);
		}
		else
		{
			Texture::Unbind(0);
		}

		shader->setBool("material.hasTexture", hasTexture);
		shader->setInt("material.textureSampler", 0);
		shader->setVec4("material.baseColor", baseColor);

		// Also set top-level uniform names
		shader->setBool("hasTexture", hasTexture);
		shader->setInt("textureSampler", 0);
		shader->setVec4("color", baseColor);
	}

	static std::shared_ptr<Shader> GetDefaultShader()
	{
		if (defaultShader && defaultShader->IsValid())
		{
			return defaultShader;
		}

		std::string vertCode;
		std::string fragCode;
		if (FileReader::Exists("assets/Unlit.vert") && FileReader::Exists("assets/Unlit.frag"))
		{
			vertCode = FileReader::Read("assets/Unlit.vert", false);
			fragCode = FileReader::Read("assets/Unlit.frag", false);
		}

		if (vertCode.empty() || fragCode.empty())
		{
			vertCode = BuiltinUnlitVertexShader;
			fragCode = BuiltinUnlitFragmentShader;
		}

		defaultShader = std::make_shared<Shader>(vertCode, fragCode);
		return defaultShader;
	}

private:
	inline static std::shared_ptr<Shader> defaultShader = nullptr;

	inline static const std::string BuiltinUnlitVertexShader = R"(
		#version 330 core
		layout (location = 0) in vec3 aPos;
		layout (location = 2) in vec4 aColor;
		layout (location = 3) in vec2 aUV;

		uniform mat4 model;
		uniform mat4 viewproj;

		out vec3 FragPos;
		out vec4 VertexColor;
		out vec2 TexCoord;

		void main() {
			vec4 worldPos = model * vec4(aPos, 1.0);
			FragPos = worldPos.xyz;
			VertexColor = aColor;
			TexCoord = aUV;
			gl_Position = viewproj * worldPos;
		}
	)";

	inline static const std::string BuiltinUnlitFragmentShader = R"(
		#version 330 core
		struct Material {
			bool hasTexture;
			sampler2D textureSampler;
			vec4 baseColor;
		};

		struct Fog {
			bool enabled;
			vec3 color;
			float density;
		};

		in vec3 FragPos;
		in vec4 VertexColor;
		in vec2 TexCoord;

		out vec4 FragColor;

		uniform vec3 viewingPosition;
		uniform Material material;
		uniform Fog fog;

		void main() {
			vec4 result = material.baseColor * VertexColor;
			if (material.hasTexture) {
				result *= texture(material.textureSampler, TexCoord);
			}
			if (fog.enabled) {
				vec3 diff = viewingPosition - FragPos;
				float distSq = dot(diff, diff);
				float fogFactor = clamp(1.0 - exp(-(fog.density * fog.density) * distSq), 0.0, 1.0);
				result.rgb = mix(result.rgb, fog.color, fogFactor);
			}
			FragColor = result;
		}
	)";
};
