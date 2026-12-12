#include "Precompiled.h"
#include "HeatHazeEffect.h"

#include "RenderObject.h"
#include "Texture.h"
#include "VertexTypes.h"

using namespace BongoEngine;
using namespace BongoEngine::Graphics;

namespace
{
	const char* gViewLayerNames[] =
	{
		"Final",
		"Scene",
		"Glow",
		"Blurred Glow",
		"Heat Mask"
	};
}

void HeatHazeEffect::Initialize(const std::filesystem::path& filePath)
{
	mVertexShader.Initialize<VertexPX>(filePath);
	mPixelShader.Initialize(filePath);
	mSampler.Initialize(Sampler::Filter::Linear, Sampler::AddressMode::Clamp);
	mHeatHazeBuffer.Initialize();
}

void HeatHazeEffect::Terminate()
{
	mHeatHazeBuffer.Terminate();
	mSampler.Terminate();
	mPixelShader.Terminate();
	mVertexShader.Terminate();
}

void HeatHazeEffect::Begin()
{
	ASSERT(mSceneTexture != nullptr && mBlurredGlowTexture != nullptr && mGlowTexture != nullptr,
		"HeatHazeEffect: scene, glow and blurred glow textures are needed");

	mVertexShader.Bind();
	mPixelShader.Bind();
	mSampler.BindPS(0);
	mHeatHazeBuffer.BindPS(0);

	mSceneTexture->BindPS(0);
	mBlurredGlowTexture->BindPS(1);
	mGlowTexture->BindPS(2);
}

void HeatHazeEffect::End()
{
	// these textures are drawn into again next frame
	Texture::UnbindPS(0);
	Texture::UnbindPS(1);
	Texture::UnbindPS(2);
}

void HeatHazeEffect::Render(const RenderObject& renderObject)
{
	mHeatHazeBuffer.Update(mHeatHazeData);
	renderObject.meshBuffer.Render();
}

void HeatHazeEffect::DebugUI()
{
	if (ImGui::CollapsingHeader("HeatHazeEffect", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Combo("View Layer##HeatHaze", &mHeatHazeData.viewLayer, gViewLayerNames, static_cast<int>(std::size(gViewLayerNames)));
		ImGui::DragFloat("Glow Intensity##HeatHaze", &mHeatHazeData.glowIntensity, 0.01f, 0.0f, 5.0f);
		ImGui::DragFloat("Haze Strength##HeatHaze", &mHeatHazeData.hazeStrength, 0.001f, 0.0f, 0.2f);
		ImGui::DragFloat("Haze Scale##HeatHaze", &mHeatHazeData.hazeScale, 0.1f, 0.1f, 50.0f);
		ImGui::DragFloat("Haze Speed##HeatHaze", &mHeatHazeData.hazeSpeed, 0.01f, 0.0f, 5.0f);
		ImGui::DragFloat("Haze Lift##HeatHaze", &mHeatHazeData.hazeLift, 0.001f, 0.0f, 0.2f);
	}
}

void HeatHazeEffect::SetSceneTexture(const Texture& texture)
{
	mSceneTexture = &texture;
}

void HeatHazeEffect::SetBlurredGlowTexture(const Texture& texture)
{
	mBlurredGlowTexture = &texture;
}

void HeatHazeEffect::SetGlowTexture(const Texture& texture)
{
	mGlowTexture = &texture;
}

void HeatHazeEffect::SetTime(float time)
{
	mHeatHazeData.time = time;
}
