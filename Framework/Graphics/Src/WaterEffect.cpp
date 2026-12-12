#include "Precompiled.h"
#include "WaterEffect.h"

#include "Camera.h"
#include "DirectionalLight.h"
#include "RenderObject.h"
#include "Texture.h"
#include "VertexTypes.h"

using namespace BongoEngine;
using namespace BongoEngine::Graphics;

namespace
{
	const char* gViewModeNames[] =
	{
		"Final",
		"Normals",
		"Water Depth",
		"Foam",
		"Refraction Only"
	};
}

void WaterEffect::Initialize(const std::filesystem::path& filePath)
{
	mVertexShader.Initialize<Vertex>(filePath);
	mPixelShader.Initialize(filePath);
	mWrapSampler.Initialize(Sampler::Filter::Linear, Sampler::AddressMode::Wrap);
	mClampSampler.Initialize(Sampler::Filter::Linear, Sampler::AddressMode::Clamp);
	mBlendState.Initialize(BlendState::Mode::AlphaBlend);
	mTransformBuffer.Initialize();
	mWaterBuffer.Initialize();
	mLightBuffer.Initialize();

	mNormalMapId = TextureManager::Get()->LoadTexture("water/water_normal.jpg");
}

void WaterEffect::Terminate()
{
	TextureManager::Get()->ReleaseTexture(mNormalMapId);
	mLightBuffer.Terminate();
	mWaterBuffer.Terminate();
	mTransformBuffer.Terminate();
	mBlendState.Terminate();
	mClampSampler.Terminate();
	mWrapSampler.Terminate();
	mPixelShader.Terminate();
	mVertexShader.Terminate();
}

void WaterEffect::Begin()
{
	ASSERT(mCamera != nullptr, "WaterEffect: no camera is set");
	ASSERT(mDirectionalLight != nullptr, "WaterEffect: no light is set");
	ASSERT(mSceneTexture != nullptr && mDepthTexture != nullptr, "WaterEffect: scene and depth textures are needed");

	mVertexShader.Bind();
	mPixelShader.Bind();
	mWrapSampler.BindPS(0);
	mClampSampler.BindPS(1);

	mTransformBuffer.BindVS(0);
	mWaterBuffer.BindVS(1);
	mWaterBuffer.BindPS(1);
	mLightBuffer.BindPS(2);

	TextureManager::Get()->BindPS(mNormalMapId, 0);
	mSceneTexture->BindPS(1);
	mDepthTexture->BindPS(2);

	LightData lightData;
	lightData.ambient = mDirectionalLight->ambient;
	lightData.diffuse = mDirectionalLight->diffuse;
	lightData.specular = mDirectionalLight->specular;
	lightData.direction = mDirectionalLight->direction;
	lightData.cameraPosition = mCamera->GetPosition();
	mLightBuffer.Update(lightData);

	// don't write depth, so the water never hides itself
	mBlendState.Set();
}

void WaterEffect::End()
{
	BlendState::ClearState();

	// the scene and depth textures get drawn into again next frame, so unbind them
	Texture::UnbindPS(1);
	Texture::UnbindPS(2);
}

void WaterEffect::Render(const RenderObject& renderObject)
{
	const Math::Matrix4 matWorld = renderObject.transform.GetMatrix();
	const Math::Matrix4 matView = mCamera->GetViewMatrix();
	const Math::Matrix4 matProj = mCamera->GetProjectionMatrix();

	TransformData transformData;
	transformData.world = Math::Transpose(matWorld);
	transformData.view = Math::Transpose(matView);
	transformData.viewProj = Math::Transpose(matView * matProj);
	mTransformBuffer.Update(transformData);

	mWaterBuffer.Update(mWaterData);

	renderObject.meshBuffer.Render();
}

void WaterEffect::DebugUI()
{
	if (ImGui::CollapsingHeader("WaterEffect", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Combo("View Layer##WaterEffect", &mWaterData.viewMode, gViewModeNames, static_cast<int>(std::size(gViewModeNames)));

		if (ImGui::TreeNode("Colors##WaterEffect"))
		{
			ImGui::ColorEdit3("Shallow", &mWaterData.shallowColor.r);
			ImGui::ColorEdit3("Deep", &mWaterData.deepColor.r);
			ImGui::ColorEdit3("Sky", &mWaterData.skyColor.r);
			ImGui::ColorEdit3("Foam", &mWaterData.foamColor.r);
			ImGui::TreePop();
		}

		if (ImGui::TreeNode("Waves##WaterEffect"))
		{
			ImGui::SliderInt("Wave Count", &mWaterData.waveCount, 0, MaxWaves);
			ImGui::Text("Keep the steepness sum under 1 or the crests fold over");
			float* speeds = &mWaterData.waveSpeeds.x;
			for (int i = 0; i < MaxWaves; ++i)
			{
				ImGui::PushID(i);
				if (ImGui::TreeNode("Wave", "Wave %d", i + 1))
				{
					Math::Vector4& wave = mWaterData.waves[i];
					ImGui::DragFloat2("Direction", &wave.x, 0.01f, -1.0f, 1.0f);
					ImGui::DragFloat("Steepness", &wave.z, 0.01f, 0.0f, 1.0f);
					ImGui::DragFloat("Wavelength", &wave.w, 0.01f, 0.1f, 20.0f);
					ImGui::DragFloat("Speed", &speeds[i], 0.01f, 0.0f, 10.0f);
					ImGui::TreePop();
				}
				ImGui::PopID();
			}
			ImGui::TreePop();
		}

		if (ImGui::TreeNode("Lighting##WaterEffect"))
		{
			ImGui::DragFloat("Normal Map Scale", &mWaterData.normalMapScale, 0.01f, 0.01f, 5.0f);
			ImGui::DragFloat("Normal Map Strength", &mWaterData.normalMapStrength, 0.01f, 0.0f, 2.0f);
			ImGui::DragFloat("Normal Scroll Speed", &mWaterData.normalScrollSpeed, 0.005f, 0.0f, 1.0f);
			ImGui::DragFloat("Shininess", &mWaterData.shininess, 1.0f, 1.0f, 500.0f);
			ImGui::DragFloat("Fresnel Power", &mWaterData.fresnelPower, 0.1f, 0.5f, 10.0f);
			ImGui::TreePop();
		}

		if (ImGui::TreeNode("Refraction##WaterEffect"))
		{
			ImGui::DragFloat("Refraction Strength", &mWaterData.refractionStrength, 0.001f, 0.0f, 0.2f);
			ImGui::DragFloat("Depth Range", &mWaterData.depthRange, 0.01f, 0.05f, 10.0f);
			ImGui::TreePop();
		}

		if (ImGui::TreeNode("Foam##WaterEffect"))
		{
			ImGui::DragFloat("Foam Amount", &mWaterData.foamAmount, 0.01f, 0.0f, 1.0f);
			ImGui::DragFloat("Contact Foam Depth", &mWaterData.foamDepth, 0.005f, 0.0f, 2.0f);
			ImGui::DragFloat("Crest Foam Height", &mWaterData.crestFoamHeight, 0.005f, 0.0f, 1.0f);
			ImGui::DragFloat("Foam Noise Scale", &mWaterData.foamNoiseScale, 0.1f, 0.1f, 20.0f);
			ImGui::TreePop();
		}

		if (ImGui::TreeNode("Ripples##WaterEffect"))
		{
			ImGui::DragFloat("Ripple Strength", &mWaterData.rippleStrength, 0.001f, 0.0f, 0.2f);
			ImGui::DragFloat("Ripple Frequency", &mWaterData.rippleFrequency, 0.1f, 0.0f, 50.0f);
			ImGui::DragFloat("Ripple Speed", &mWaterData.rippleSpeed, 0.1f, 0.0f, 20.0f);
			ImGui::DragFloat("Ripple Fade Distance", &mWaterData.rippleFadeDistance, 0.01f, 0.1f, 10.0f);
			ImGui::TreePop();
		}
	}
}

void WaterEffect::SetCamera(const Camera& camera)
{
	mCamera = &camera;
}

void WaterEffect::SetDirectionalLight(const DirectionalLight& directionalLight)
{
	mDirectionalLight = &directionalLight;
}

void WaterEffect::SetTime(float time)
{
	mWaterData.time = time;
}

void WaterEffect::SetSceneTexture(const Texture& sceneTexture)
{
	mSceneTexture = &sceneTexture;
}

void WaterEffect::SetDepthTexture(const Texture& depthTexture, float maxDepth)
{
	mDepthTexture = &depthTexture;
	mWaterData.maxDepth = maxDepth;
}

void WaterEffect::SetObject(int index, const Math::Vector3& position, float radius)
{
	ASSERT(index >= 0 && index < MaxObjects, "WaterEffect: object index out of range");
	mWaterData.objects[index] = { position.x, position.y, position.z, radius };
}

void WaterEffect::SetObjectCount(int count)
{
	mWaterData.objectCount = std::clamp(count, 0, MaxObjects);
}
