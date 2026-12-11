#pragma once

#include <memory>
#include <string>
#include <vector>
#include <algorithm>
#include <glm/glm.hpp>

#include "WorldspaceMaterial.h"
#include "core/rendering/Renderer.h"
#include "core/inbuilt/components/PointLight.h"
#include "core/rendering/texture/Texture.h"
#include "core/asset_management/FileReader.h"
#include "core/FallBacks.h"

class DefaultMaterial : public WorldspaceMaterial {
public:
	Texture* texture = nullptr;
	Texture* normalMap = nullptr;
	Texture* roughnessMap = nullptr;
	glm::vec4 baseColor = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
	glm::vec3 ambient = glm::vec3(0.1f);
	float specularStrength = 0.5f;
	float shininess = 32.0f;
	bool receive_shadows = true;

	explicit DefaultMaterial(std::shared_ptr<Shader> shader = GetDefaultShader()) 
		: WorldspaceMaterial(std::move(shader)) {}
	~DefaultMaterial() override = default;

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

		SendLightsToShader(lights);
		SendShadowsToShader(lights);

		const bool hasNormalMap = normalMap && normalMap->IsValid();
		if (hasNormalMap)
		{
			normalMap->Bind(1);
		}
		else
		{
			Texture::Unbind(1);
		}

		const bool hasRoughnessMap = roughnessMap && roughnessMap->IsValid();
		if (hasRoughnessMap)
		{
			roughnessMap->Bind(2);
		}
		else
		{
			Texture::Unbind(2);
		}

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

		shader->setBool("material.hasNormalMap", hasNormalMap);
		shader->setInt("material.normalMap", 1);

		shader->setBool("material.hasRoughnessMap", hasRoughnessMap);
		shader->setInt("material.roughnessMap", 2);
		
		shader->setVec4("material.baseColor", baseColor);
		shader->setVec3("material.ambient", ambient);
		shader->setFloat("material.specularStrength", specularStrength);
		shader->setFloat("material.shininess", shininess);
		shader->setBool("material.receive_shadows", receive_shadows);

		const std::vector<glm::mat4>* bones = Renderer::GetActiveBoneMatrices();
		const bool hasSkinning = (bones != nullptr && !bones->empty());
		shader->setBool("useSkinning", hasSkinning);
		if (hasSkinning)
		{
			const int boneCount = static_cast<int>(std::min<std::size_t>(bones->size(), 128));
			shader->setMat4Array("boneMatrices", bones->data(), boneCount);
		}
	}

	static std::shared_ptr<Shader> GetDefaultShader()
	{
		if (defaultShader && defaultShader->IsValid())
		{
			return defaultShader;
		}

		std::string vertCode;
		std::string fragCode;
		if (FileReader::Exists("assets/Default.vert") && FileReader::Exists("assets/Default.frag"))
		{
			vertCode = FileReader::Read("assets/Default.vert", false);
			fragCode = FileReader::Read("assets/Default.frag", false);
		}

		if (vertCode.empty() || fragCode.empty())
		{
			vertCode = BuiltinDefaultVertexShader;
			fragCode = BuiltinDefaultFragmentShader;
		}

		defaultShader = std::make_shared<Shader>(vertCode, fragCode);
		return defaultShader;
	}

private:
	inline static std::shared_ptr<Shader> defaultShader = nullptr;

	void SendShadowsToShader(const std::vector<Light*>& lights) const
	{
		if (!shader || !shader->IsValid()) return;

		for (int s = 0; s < Renderer::MAX_SHADOW_LIGHTS; ++s)
		{
			shader->setInt(
				"shadowMaps[" + std::to_string(s) + "]",
				static_cast<int>(Renderer::SHADOW_TEXTURE_UNIT_START + s)
			);
		}

		for (int s = 0; s < Renderer::MAX_2D_SHADOW_LIGHTS; ++s)
		{
			shader->setInt(
				"dirSpotShadowMaps[" + std::to_string(s) + "]",
				static_cast<int>(Renderer::SHADOW_2D_TEXTURE_UNIT_START + s)
			);
		}

		const int maxLights = 16;
		const int lightCount = static_cast<int>(std::min(lights.size(), static_cast<std::size_t>(maxLights)));

		for (int i = 0; i < lightCount; ++i)
		{
			Light* light = lights[i];
			if (!light || !light->lightSource) continue;

			const int shadowIndex = Renderer::GetShadowMapIndex(light->lightSource);
			const int maxAllowed = (dynamic_cast<const PointLight*>(light->lightSource) != nullptr)
				? Renderer::MAX_SHADOW_LIGHTS
				: Renderer::MAX_2D_SHADOW_LIGHTS;
			const bool castsShadows = light->lightSource->cast_shadows
				&& shadowIndex >= 0
				&& shadowIndex < maxAllowed;

			const std::string prefix = "lights[" + std::to_string(i) + "].";
			shader->setBool(prefix + "castShadows", castsShadows);
			shader->setInt(prefix + "shadowMapIndex", castsShadows ? shadowIndex : -1);
			shader->setFloat(prefix + "shadowFarPlane", Renderer::GetShadowFarPlane(light->lightSource));
			shader->setMat4(prefix + "lightSpaceMatrix", Renderer::GetLightSpaceMatrix(light->lightSource));
		}
	}

	inline static const std::string BuiltinDefaultVertexShader = R"(
		#version 330 core
		layout (location = 0) in vec3 aPos;
		layout (location = 1) in vec3 aNormal;
		layout (location = 2) in vec4 aColor;
		layout (location = 3) in vec2 aUV;
		layout (location = 4) in vec3 aTangent;
		layout (location = 5) in ivec4 aBoneIDs;
		layout (location = 6) in vec4 aBoneWeights;

		uniform mat4 model;
		uniform mat4 viewproj;
		uniform bool useSkinning;
		uniform mat4 boneMatrices[128];

		out vec3 FragPos;
		out vec3 Normal;
		out vec4 VertexColor;
		out vec2 TexCoord;
		out vec3 Tangent;

		void main() {
			vec4 localPos = vec4(aPos, 1.0);
			vec3 localNormal = aNormal;
			vec3 localTangent = aTangent;

			if (useSkinning) {
				mat4 skinMat = mat4(0.0);
				float totalW = 0.0;
				for (int i = 0; i < 4; ++i) {
					int id = aBoneIDs[i];
					float w = aBoneWeights[i];
					if (id >= 0 && id < 128 && w > 0.0) {
						skinMat += boneMatrices[id] * w;
						totalW += w;
					}
				}
				if (totalW > 0.0001) {
					localPos = skinMat * localPos;
					mat3 skinMat3 = mat3(skinMat);
					localNormal = skinMat3 * localNormal;
					localTangent = skinMat3 * localTangent;
				}
			}

			vec4 worldPos = model * localPos;
			mat3 normalMatrix = mat3(transpose(inverse(model)));
			FragPos = worldPos.xyz;
			Normal = normalMatrix * localNormal;
			Tangent = normalMatrix * localTangent;
			VertexColor = aColor;
			TexCoord = aUV;
			gl_Position = viewproj * worldPos;
		}
	)";

	inline static const std::string BuiltinDefaultFragmentShader = R"(
		#version 330 core
		struct Light {
			int type;
			vec3 position;
			vec3 direction;
			vec3 color;
			float intensity;
			float range;
			float innerCutoff;
			float outerCutoff;
			bool castShadows;
			int shadowMapIndex;
			float shadowFarPlane;
			mat4 lightSpaceMatrix;
		};

		struct Material {
			bool hasTexture;
			sampler2D textureSampler;
			bool hasNormalMap;
			sampler2D normalMap;
			bool hasRoughnessMap;
			sampler2D roughnessMap;
			vec4 baseColor;
			vec3 ambient;
			float specularStrength;
			float shininess;
			bool receive_shadows;
		};

		struct Fog {
			bool enabled;
			vec3 color;
			float density;
		};

		in vec3 FragPos;
		in vec3 Normal;
		in vec4 VertexColor;
		in vec2 TexCoord;
		in vec3 Tangent;

		out vec4 FragColor;

		uniform vec3 viewingPosition;
		uniform int numLights;
		uniform Light lights[16];
		uniform Material material;
		uniform Fog fog;
		uniform samplerCube shadowMaps[4];
		uniform sampler2D dirSpotShadowMaps[4];

		float SampleShadowCubemap(int index, vec3 dir) {
			if (index == 0) return texture(shadowMaps[0], dir).r;
			if (index == 1) return texture(shadowMaps[1], dir).r;
			if (index == 2) return texture(shadowMaps[2], dir).r;
			if (index == 3) return texture(shadowMaps[3], dir).r;
			return 1.0;
		}

		float SampleDirSpotShadowMap(int index, vec2 uv) {
			if (index == 0) return texture(dirSpotShadowMaps[0], uv).r;
			if (index == 1) return texture(dirSpotShadowMaps[1], uv).r;
			if (index == 2) return texture(dirSpotShadowMaps[2], uv).r;
			if (index == 3) return texture(dirSpotShadowMaps[3], uv).r;
			return 1.0;
		}

		vec2 GetDirSpotTexelSize(int index) {
			if (index == 0) return 1.0 / vec2(textureSize(dirSpotShadowMaps[0], 0));
			if (index == 1) return 1.0 / vec2(textureSize(dirSpotShadowMaps[1], 0));
			if (index == 2) return 1.0 / vec2(textureSize(dirSpotShadowMaps[2], 0));
			if (index == 3) return 1.0 / vec2(textureSize(dirSpotShadowMaps[3], 0));
			return vec2(1.0 / 1024.0);
		}

		float CalculatePointShadow(int shadowIndex, vec3 fragPos, vec3 lightPos, vec3 normal, float farPlane) {
			vec3 fragToLight = fragPos - lightPos;
			float currentDepth = length(fragToLight);
			if (currentDepth >= farPlane) {
				return 0.0;
			}

			// Interpolate the bias based on the surface angle to reduce shadow acne
			vec3 lightDir = normalize(lightPos - fragPos);
			float bias = mix(0.05, 0.015, max(dot(normal, lightDir), 0.0));

			// Average nearby samples around the shadow ray to soften jagged edges
			float shadow = 0.0;
			float offsetStep = 0.025;
			int samples = 0;

			for (int x = -1; x <= 1; x++) {
				for (int y = -1; y <= 1; y++) {
					for (int z = -1; z <= 1; z++) {
						vec3 offset = vec3(x, y, z) * offsetStep;
						float closestDepth = SampleShadowCubemap(shadowIndex, fragToLight + offset) * farPlane;

						// Smoothly fade the shadow test instead of a hard cut
						shadow += smoothstep(closestDepth + bias * 0.5, closestDepth + bias * 1.5, currentDepth);
						samples++;
					}
				}
			}

			return shadow / float(samples);
		}

		float CalculateDirSpotShadow(int shadowIndex, mat4 lightSpaceMatrix, vec3 fragPos, vec3 normal, vec3 lightDir) {
			vec4 fragPosLightSpace = lightSpaceMatrix * vec4(fragPos, 1.0);
			vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
			projCoords = projCoords * 0.5 + 0.5;

			if (projCoords.z > 1.0 || projCoords.x < 0.0 || projCoords.x > 1.0 || projCoords.y < 0.0 || projCoords.y > 1.0) {
				return 0.0;
			}

			float bias = mix(0.005, 0.0005, max(dot(normal, lightDir), 0.0));
			vec2 texelSize = GetDirSpotTexelSize(shadowIndex);

			float shadow = 0.0;
			for (int x = -1; x <= 1; ++x) {
				for (int y = -1; y <= 1; ++y) {
					float closestDepth = SampleDirSpotShadowMap(shadowIndex, projCoords.xy + vec2(x, y) * texelSize);
					shadow += smoothstep(closestDepth + bias * 0.5, closestDepth + bias * 1.5, projCoords.z);
				}
			}

			return shadow / 9.0;
		}

		void main() {
			vec4 albedo = material.baseColor * VertexColor;
			if (material.hasTexture) {
				albedo *= texture(material.textureSampler, TexCoord);
			}

			vec3 norm = normalize(Normal);
			if (material.hasNormalMap && length(Tangent) > 0.0001) {
				vec3 T = normalize(Tangent - dot(Tangent, norm) * norm);
				vec3 B = cross(norm, T);
				mat3 TBN = mat3(T, B, norm);
				vec3 sampledNormal = texture(material.normalMap, TexCoord).rgb * 2.0 - 1.0;
				norm = normalize(TBN * sampledNormal);
			}

			float specStrength = material.specularStrength;
			if (material.hasRoughnessMap) {
				float roughness = texture(material.roughnessMap, TexCoord).r;
				specStrength *= (1.0 - roughness);
			}

			vec3 viewDir = normalize(viewingPosition - FragPos);
			vec3 lighting = material.ambient * albedo.rgb;

			int count = min(numLights, 16);
			for (int i = 0; i < count; ++i) {
				vec3 lightDir;
				float attenuation = 1.0;

				if (lights[i].type == 1) {
					lightDir = normalize(-lights[i].direction);
				} else {
					vec3 toLight = lights[i].position - FragPos;
					float dist = length(toLight);
					lightDir = (dist > 0.0001) ? (toLight / dist) : vec3(0.0, 1.0, 0.0);

					float dRatio = clamp(dist / max(lights[i].range, 0.001), 0.0, 1.0);
					float smoothWindow = pow(1.0 - pow(dRatio, 4.0), 2.0);
					attenuation = smoothWindow / (1.0 + 0.09 * dist + 0.032 * dist * dist);

					if (lights[i].type == 2) {
						float theta = dot(-lightDir, normalize(lights[i].direction));
						float epsilon = max(lights[i].innerCutoff - lights[i].outerCutoff, 0.0001);
						float spotFactor = clamp((theta - lights[i].outerCutoff) / epsilon, 0.0, 1.0);
						attenuation *= spotFactor;
					}
				}

				vec3 lightRadiance = lights[i].color * lights[i].intensity;

				float diff = max(dot(norm, lightDir), 0.0);
				vec3 diffuse = diff * lightRadiance * albedo.rgb;

				vec3 reflectDir = reflect(-lightDir, norm);
				float spec = pow(max(dot(viewDir, reflectDir), 0.0), max(material.shininess, 1.0));
				spec *= smoothstep(0.0, 0.15, diff);
				vec3 specular = specStrength * spec * lightRadiance;

				float shadow = 0.0;
				if (material.receive_shadows && lights[i].castShadows && lights[i].shadowMapIndex >= 0) {
					if (lights[i].type == 0) {
						shadow = CalculatePointShadow(
							lights[i].shadowMapIndex,
							FragPos,
							lights[i].position,
							norm,
							lights[i].shadowFarPlane
						);
					} else {
						shadow = CalculateDirSpotShadow(
							lights[i].shadowMapIndex,
							lights[i].lightSpaceMatrix,
							FragPos,
							norm,
							lightDir
						);
					}
				}

				lighting += (1.0 - shadow) * attenuation * (diffuse + specular);
			}

			if (fog.enabled) {
				vec3 diff = viewingPosition - FragPos;
				float distSq = dot(diff, diff);
				float fogFactor = clamp(1.0 - exp(-(fog.density * fog.density) * distSq), 0.0, 1.0);
				lighting = mix(lighting, fog.color, fogFactor);
			}

			FragColor = vec4(lighting, albedo.a);
		}
	)";
};