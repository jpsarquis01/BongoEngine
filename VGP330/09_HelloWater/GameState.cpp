#include "GameState.h"

using namespace BongoEngine;
using namespace BongoEngine::Graphics;
using namespace BongoEngine::Input;

void GameState::Initialize()
{
	// Setup camera
	mCamera.SetPosition({ 0.0f, 3.0f, -7.0f });
	mCamera.SetLookAt({ 0.0f, 0.5f, 0.0f });

	// Setup directional light
	mDirectionalLight.direction = Math::Normalize({ 1.0f, -1.0f, 1.0f });
	mDirectionalLight.ambient = { 0.5f, 0.5f, 0.5f, 1.0f };
	mDirectionalLight.diffuse = { 0.8f, 0.8f, 0.8f, 1.0f };
	mDirectionalLight.specular = { 0.9f, 0.9f, 0.9f, 1.0f };

	// Setup render objects
	mCharacter.Initialize(L"Character01/Bongo.model");
	mCharacter.transform.position = { 0.0f, 0.0f, 0.0f };

	mCharacter2.Initialize(L"Character01/Bongo2.model");
	mCharacter2.transform.position = { -2.0f, 0.0f, 0.0f };

	mCharacter3.Initialize(L"Character01/Bongo3.model");
	mCharacter3.transform.position = { 2.0f, 0.0f, 0.0f };

	Mesh groundMesh = MeshBuilder::CreatePlane(10, 10, 1.0f);
	mGround.meshBuffer.Initialize(groundMesh);
	mGround.diffuseMapId = TextureManager::Get()->LoadTexture("misc/concrete.jpg");

	// water grid: lots of small squares so the waves (step 2) look smooth
	Mesh waterMesh = MeshBuilder::CreatePlane(80, 80, 0.1f);
	mWater.meshBuffer.Initialize(waterMesh);
	mWater.transform.position = { 0.0f, mWaterHeight, 0.0f };

	// Setup Effect
	std::filesystem::path shaderPath = L"../../Assets/Shaders/Standard.fx";
	mStandardEffect.Initialize(shaderPath);
	mStandardEffect.SetCamera(mCamera);
	mStandardEffect.SetDirectionalLight(mDirectionalLight);

	// Setup water
	mDepthEffect.Initialize();
	mDepthEffect.SetCamera(mCamera);

	shaderPath = L"../../Assets/Shaders/Water.fx";
	mWaterEffect.Initialize(shaderPath);
	mWaterEffect.SetCamera(mCamera);

	GraphicsSystem* gs = GraphicsSystem::Get();
	const uint32_t screenWidth = gs->GetBackBufferWidth();
	const uint32_t screenHeight = gs->GetBackBufferHeight();
	mSceneTarget.Initialize(screenWidth, screenHeight, RenderTarget::Format::RGBA_U8);
}

void GameState::Terminate()
{
	mSceneTarget.Terminate();
	mWaterEffect.Terminate();
	mDepthEffect.Terminate();
	mWater.Terminate();
	mGround.Terminate();
	mCharacter3.Terminate();
	mCharacter2.Terminate();
	mCharacter.Terminate();
	mStandardEffect.Terminate();
}

void GameState::Update(float deltaTime)
{
	UpdateCamera(deltaTime);
	mWater.transform.position.y = mWaterHeight;
}

void GameState::Render()
{
	// 1. depth of everything except the water, seen from the main camera
	mDepthEffect.Begin();
		mDepthEffect.Render(mCharacter);
		mDepthEffect.Render(mCharacter2);
		mDepthEffect.Render(mCharacter3);
		mDepthEffect.Render(mGround);
	mDepthEffect.End();

	// 2. color of everything except the water, into a texture
	mSceneTarget.BeginRender();
		RenderScene();
	mSceneTarget.EndRender();

	// 3. the scene again, this time on screen (this also fills the screen's depth buffer)
	RenderScene();

	// 4. the water last, blended on top. Things in front of it still hide it
	if (mShowWater)
	{
		mWaterEffect.SetTime(Core::TimeUtil::GetTime());
		mWaterEffect.Begin();
			mWaterEffect.Render(mWater);
		mWaterEffect.End();
	}
}

void GameState::RenderScene()
{
	mStandardEffect.Begin();
		mStandardEffect.Render(mCharacter);
		mStandardEffect.Render(mCharacter2);
		mStandardEffect.Render(mCharacter3);
		mStandardEffect.Render(mGround);
	mStandardEffect.End();
}

void GameState::DebugUI()
{
	ImGui::Begin("Debug", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
		ImGui::Checkbox("Show Water", &mShowWater);
		ImGui::DragFloat("Water Height", &mWaterHeight, 0.01f, -2.0f, 3.0f);
		mWaterEffect.DebugUI();
		mDepthEffect.DebugUI();

		if (ImGui::CollapsingHeader("Scene Texture", ImGuiTreeNodeFlags_DefaultOpen))
		{
			ImGui::Image(
				mSceneTarget.GetRawData(),
				{ 256, 144 },
				{ 0, 0 },
				{ 1, 1 },
				{ 1, 1, 1, 1 },
				{ 1, 1, 1, 1 });
		}
	ImGui::End();
}

void GameState::UpdateCamera(float deltaTime)
{
	InputSystem* input = InputSystem::Get();
	const float moveSpeed = input->IsKeyDown(KeyCode::LSHIFT) ? 10.0f : 1.0f;
	const float turnSpeed = 0.1f;

	if (input->IsKeyDown(KeyCode::W))
	{
		mCamera.Walk(moveSpeed * deltaTime);
	}
	if (input->IsKeyDown(KeyCode::S))
	{
		mCamera.Walk(-moveSpeed * deltaTime);
	}
	if (input->IsKeyDown(KeyCode::D))
	{
		mCamera.Strafe(moveSpeed * deltaTime);
	}
	if (input->IsKeyDown(KeyCode::A))
	{
		mCamera.Strafe(-moveSpeed * deltaTime);
	}
	if (input->IsKeyDown(KeyCode::E))
	{
		mCamera.Rise(moveSpeed * deltaTime);
	}
	if (input->IsKeyDown(KeyCode::Q))
	{
		mCamera.Rise(-moveSpeed * deltaTime);
	}

	if (input->IsMouseDown(MouseButton::RBUTTON))
	{
		mCamera.Yaw(input->GetMouseMoveX() * turnSpeed * deltaTime);
		mCamera.Pitch(input->GetMouseMoveY() * turnSpeed * deltaTime);
	}
}
