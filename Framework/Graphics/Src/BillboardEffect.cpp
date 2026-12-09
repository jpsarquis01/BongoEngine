#include "Precompiled.h"
#include "BillboardEffect.h"

#include  "Camera.h"
#include "RenderObject.h"
#include "TextureManager.h"
#include "VertexTypes.h"

using namespace BongoEngine;
using namespace BongoEngine::Graphics;

void BillboardEffect::Initialize()
{
	std::filesystem::path shaderPath = L"../../Assets/Shaders/DoTexture.fx";
	mVertexShader.Initialize<VertexPX>(shaderPath);
	mPixelShader.Initialize(shaderPath);
	mTransformBuffer.Initialize();
	mSampler.Initialize(Sampler::Filter::Linear, Sampler::AddressMode::Wrap);
	mBlendState.Initialize(BlendState::Mode::AlphaBlend);
}
void BillboardEffect::Terminate()
{
	mBlendState.Terminate();
	mSampler.Terminate();
	mTransformBuffer.Terminate();
	mPixelShader.Terminate();
	mVertexShader.Terminate();
}
void BillboardEffect::Begin()
{
	mVertexShader.Bind();
	mPixelShader.Bind();
	mTransformBuffer.BindVS(0);
	mSampler.BindPS(0);
	mBlendState.Set();
}
void BillboardEffect::End()
{
	Texture::UnbindPS(0);
	BlendState::ClearState();
}
void BillboardEffect::Render(const RenderObject& renderObject)
{
	Math::Matrix4 matView = mCamera->GetViewMatrix();
	Math::Matrix4 matWV = Math::Matrix4::Translation(Math::TransformCoord(renderObject.transform.position, matView));
	Math::Matrix4 matProj = mCamera->GetProjectionMatrix();

	TransformData data;
	data.wvp = Math::Transpose(matWV * matProj);
	mTransformBuffer.Update(data);
	TextureManager::Get()->BindPS(renderObject.diffuseMapId, 0);
	renderObject.meshBuffer.Render();
}
void BillboardEffect::SetCamera(const Camera& camera)
{
	mCamera = &camera;
}