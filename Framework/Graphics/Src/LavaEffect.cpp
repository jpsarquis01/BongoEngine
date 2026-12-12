#include "Precompiled.h"
#include "LavaEffect.h"

#include "Camera.h"
#include "DirectionalLight.h"
#include "RenderObject.h"
#include "VertexTypes.h"

using namespace BongoEngine;
using namespace BongoEngine::Graphics;

namespace
{
	const char* gViewModeNames[] =
	{
		"Final",
		"Cool Value",
		"Crust Mask",
		"Glow",
		"Flow Noise"
	};
}

void LavaEffect::Initialize(const std::filesystem::path& filePath)
{
	mVertexShader.Initialize<Vertex>(filePath);
	mPixelShader.Initialize(filePath);
	mTransformBuffer.Initialize();
	mLavaBuffer.Initialize();
	mLightBuffer.Initialize();
}

void LavaEffect::Terminate()
{
	mLightBuffer.Terminate();
	mLavaBuffer.Terminate();
	mTransformBuffer.Terminate();
	mPixelShader.Terminate();
	mVertexShader.Terminate();
}

void LavaEffect::Begin(Pass pass)
{
	ASSERT(mCamera != nullptr, "LavaEffect: no camera is set");
	ASSERT(mDirectionalLight != nullptr, "LavaEffect: no light is set");
	mPass = pass;

	mVertexShader.Bind();
	mPixelShader.Bind();

	mTransformBuffer.BindVS(0);
	mLavaBuffer.BindVS(1);
	mLavaBuffer.BindPS(1);
	mLightBuffer.BindPS(2);

	LightData lightData;
	lightData.ambient = mDirectionalLight->ambient;
	lightData.diffuse = mDirectionalLight->diffuse;
	lightData.specular = mDirectionalLight->specular;
	lightData.direction = mDirectionalLight->direction;
	lightData.cameraPosition = mCamera->GetPosition();
	mLightBuffer.Update(lightData);
}

void LavaEffect::End()
{
}

void LavaEffect::Render(const RenderObject& renderObject)
{
	UpdateTransform(renderObject.transform.GetMatrix());

	mLavaData.passMode = (mPass == Pass::Glow) ? 1 : 0;
	mLavaBuffer.Update(mLavaData);

	renderObject.meshBuffer.Render();
}

void LavaEffect::RenderBlocker(const RenderObject& renderObject)
{
	UpdateTransform(renderObject.transform.GetMatrix());

	mLavaData.passMode = 2;
	mLavaBuffer.Update(mLavaData);

	renderObject.meshBuffer.Render();
}

void LavaEffect::RenderBlocker(const RenderGroup& renderGroup)
{
	UpdateTransform(renderGroup.transform.GetMatrix());

	mLavaData.passMode = 2;
	mLavaBuffer.Update(mLavaData);

	for (const RenderObject& renderObject : renderGroup.renderObjects)
	{
		renderObject.meshBuffer.Render();
	}
}

void LavaEffect::UpdateTransform(const Math::Matrix4& matWorld)
{
	const Math::Matrix4 matView = mCamera->GetViewMatrix();
	const Math::Matrix4 matProj = mCamera->GetProjectionMatrix();

	TransformData transformData;
	transformData.world = Math::Transpose(matWorld);
	transformData.viewProj = Math::Transpose(matView * matProj);
	mTransformBuffer.Update(transformData);
}

void LavaEffect::DebugUI()
{
	if (ImGui::CollapsingHeader("LavaEffect", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Combo("View Layer##LavaEffect", &mLavaData.viewMode, gViewModeNames, static_cast<int>(std::size(gViewModeNames)));
		ImGui::SliderFloat("Cool##LavaEffect", &mLavaData.cool, -1.0f, 1.0f);
		ImGui::DragFloat("Cool Distance##LavaEffect", &mLavaData.coolDistance, 0.1f, 0.5f, 50.0f);
		ImGui::DragFloat("Flow Speed##LavaEffect", &mLavaData.flowSpeed, 0.01f, 0.0f, 3.0f);
		ImGui::DragFloat("Flow Scale##LavaEffect", &mLavaData.flowScale, 0.01f, 0.05f, 5.0f);
		ImGui::DragFloat("Crust Scale##LavaEffect", &mLavaData.crustScale, 0.01f, 0.1f, 10.0f);
		ImGui::DragFloat("Crack Size##LavaEffect", &mLavaData.crackSize, 0.005f, 0.0f, 1.0f);
		ImGui::DragFloat("Glow Strength##LavaEffect", &mLavaData.glowStrength, 0.01f, 0.0f, 3.0f);
		ImGui::DragFloat("Bubble Height##LavaEffect", &mLavaData.bubbleHeight, 0.005f, 0.0f, 1.0f);
		ImGui::DragFloat2("Source (x, z)##LavaEffect", &mLavaData.sourceX, 0.05f);
		ImGui::DragFloat("Water Edge X##LavaEffect", &mLavaData.waterEdgeX, 0.05f, -6.0f, 6.0f);
		ImGui::DragFloat("Obsidian Band##LavaEffect", &mLavaData.contactSize, 0.01f, 0.01f, 5.0f);
		ImGui::DragFloat("Obsidian Shine##LavaEffect", &mLavaData.shininess, 1.0f, 1.0f, 500.0f);

		if (ImGui::TreeNode("Colors##LavaEffect"))
		{
			ImGui::ColorEdit3("Crust", &mLavaData.crustColor.r);
			ImGui::ColorEdit3("Red", &mLavaData.redColor.r);
			ImGui::ColorEdit3("Orange", &mLavaData.orangeColor.r);
			ImGui::ColorEdit3("Yellow", &mLavaData.yellowColor.r);
			ImGui::ColorEdit3("Obsidian", &mLavaData.obsidianColor.r);
			ImGui::TreePop();
		}
	}
}

void LavaEffect::SetCamera(const Camera& camera)
{
	mCamera = &camera;
}

void LavaEffect::SetDirectionalLight(const DirectionalLight& directionalLight)
{
	mDirectionalLight = &directionalLight;
}

void LavaEffect::SetTime(float time)
{
	mLavaData.time = time;
}

float LavaEffect::GetWaterEdge() const
{
	return mLavaData.waterEdgeX;
}
