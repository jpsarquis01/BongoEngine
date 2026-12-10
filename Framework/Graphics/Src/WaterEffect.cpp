#include "Precompiled.h"
#include "WaterEffect.h"

#include "Camera.h"
#include "RenderObject.h"
#include "VertexTypes.h"

using namespace BongoEngine;
using namespace BongoEngine::Graphics;

void WaterEffect::Initialize(const std::filesystem::path& filePath)
{
	mVertexShader.Initialize<Vertex>(filePath);
	mPixelShader.Initialize(filePath);
	mSampler.Initialize(Sampler::Filter::Linear, Sampler::AddressMode::Wrap);
	mBlendState.Initialize(BlendState::Mode::AlphaBlend);
	mTransformBuffer.Initialize();
	mWaterBuffer.Initialize();
}

void WaterEffect::Terminate()
{
	mWaterBuffer.Terminate();
	mTransformBuffer.Terminate();
	mBlendState.Terminate();
	mSampler.Terminate();
	mPixelShader.Terminate();
	mVertexShader.Terminate();
}

void WaterEffect::Begin()
{
	ASSERT(mCamera != nullptr, "WaterEffect: no camera is set");

	mVertexShader.Bind();
	mPixelShader.Bind();
	mSampler.BindPS(0);

	mTransformBuffer.BindVS(0);
	mWaterBuffer.BindVS(1);
	mWaterBuffer.BindPS(1);

	// see-through: blend with what is already on screen, and don't write depth
	mBlendState.Set();
}

void WaterEffect::End()
{
	BlendState::ClearState();
}

void WaterEffect::Render(const RenderObject& renderObject)
{
	const Math::Matrix4 matWorld = renderObject.transform.GetMatrix();
	const Math::Matrix4 matView = mCamera->GetViewMatrix();
	const Math::Matrix4 matProj = mCamera->GetProjectionMatrix();

	TransformData transformData;
	transformData.wvp = Math::Transpose(matWorld * matView * matProj);
	transformData.world = Math::Transpose(matWorld);
	mTransformBuffer.Update(transformData);

	mWaterBuffer.Update(mWaterData);

	renderObject.meshBuffer.Render();
}

void WaterEffect::DebugUI()
{
	if (ImGui::CollapsingHeader("WaterEffect", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::ColorEdit4("Water Color##WaterEffect", &mWaterData.waterColor.r);
	}
}

void WaterEffect::SetCamera(const Camera& camera)
{
	mCamera = &camera;
}

void WaterEffect::SetTime(float time)
{
	mWaterData.time = time;
}
