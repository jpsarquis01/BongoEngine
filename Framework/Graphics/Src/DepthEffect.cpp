#include "Precompiled.h"
#include "DepthEffect.h"

#include "Camera.h"
#include "GraphicsSystem.h"
#include "RenderObject.h"
#include "VertexTypes.h"

using namespace BongoEngine;
using namespace BongoEngine::Graphics;

void DepthEffect::Initialize()
{
	std::filesystem::path shaderPath = L"../../Assets/Shaders/Depth.fx";
	mVertexShader.Initialize<Vertex>(shaderPath);
	mPixelShader.Initialize(shaderPath);
	mTransformBuffer.Initialize();

	// same size as the screen, so pixel (x, y) here is pixel (x, y) on screen
	GraphicsSystem* gs = GraphicsSystem::Get();
	const uint32_t screenWidth = gs->GetBackBufferWidth();
	const uint32_t screenHeight = gs->GetBackBufferHeight();
	mDepthMapRenderTarget.Initialize(screenWidth, screenHeight, RenderTarget::Format::RGBA_F32);
}

void DepthEffect::Terminate()
{
	mDepthMapRenderTarget.Terminate();
	mTransformBuffer.Terminate();
	mPixelShader.Terminate();
	mVertexShader.Terminate();
}

void DepthEffect::Begin()
{
	ASSERT(mCamera != nullptr, "DepthEffect: no camera is set");

	mVertexShader.Bind();
	mPixelShader.Bind();
	mTransformBuffer.BindVS(0);
	mTransformBuffer.BindPS(0);	// the PS needs maxDepth too

	// cleared to white = "very far away" where nothing is drawn
	mDepthMapRenderTarget.BeginRender(Colors::White);
}

void DepthEffect::End()
{
	mDepthMapRenderTarget.EndRender();
}

void DepthEffect::Render(const RenderObject& renderObject)
{
	const Math::Matrix4 matWorld = renderObject.transform.GetMatrix();
	const Math::Matrix4 matView = mCamera->GetViewMatrix();
	const Math::Matrix4 matProj = mCamera->GetProjectionMatrix();

	TransformData data;
	data.wvp = Math::Transpose(matWorld * matView * matProj);
	data.wv = Math::Transpose(matWorld * matView);
	data.maxDepth = mMaxDepth;
	mTransformBuffer.Update(data);

	renderObject.meshBuffer.Render();
}

void DepthEffect::Render(const RenderGroup& renderGroup)
{
	const Math::Matrix4 matWorld = renderGroup.transform.GetMatrix();
	const Math::Matrix4 matView = mCamera->GetViewMatrix();
	const Math::Matrix4 matProj = mCamera->GetProjectionMatrix();

	TransformData data;
	data.wvp = Math::Transpose(matWorld * matView * matProj);
	data.wv = Math::Transpose(matWorld * matView);
	data.maxDepth = mMaxDepth;
	mTransformBuffer.Update(data);

	for (const RenderObject& renderObject : renderGroup.renderObjects)
	{
		renderObject.meshBuffer.Render();
	}
}

void DepthEffect::DebugUI()
{
	if (ImGui::CollapsingHeader("DepthEffect", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Text("Camera DepthMap (black = close, white = far)");
		ImGui::Image(
			mDepthMapRenderTarget.GetRawData(),
			{ 256, 144 },
			{ 0, 0 },
			{ 1, 1 },
			{ 1, 1, 1, 1 },
			{ 1, 1, 1, 1 });
		ImGui::DragFloat("Max Depth##DepthEffect", &mMaxDepth, 0.5f, 1.0f, 1000.0f);
	}
}

void DepthEffect::SetCamera(const Camera& camera)
{
	mCamera = &camera;
}

const Texture& DepthEffect::GetDepthMap() const
{
	return mDepthMapRenderTarget;
}

float DepthEffect::GetMaxDepth() const
{
	return mMaxDepth;
}
