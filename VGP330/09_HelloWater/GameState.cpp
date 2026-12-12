#include "GameState.h"
#include <cmath>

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

	// sandy ground, tilted so the front comes out of the water (shore) and the back is deep
	Mesh groundMesh = MeshBuilder::CreatePlane(20, 20, 1.0f);
	mGround.meshBuffer.Initialize(groundMesh);
	mGround.diffuseMapId = TextureManager::Get()->LoadTexture("terrain/dirt_seamless.jpg");
	mGround.transform.rotation = Math::Quaternion::CreateFromAxisAngle(Math::Vector3::XAxis, mGroundTilt);

	// rocks sticking out of the water (squashed spheres) for contact foam
	Mesh rockMesh = MeshBuilder::CreateSphere(30, 30, 0.6f);
	const TextureId rockTextureId = TextureManager::Get()->LoadTexture("mountain/mountain_texture.jpg");
	mRock.meshBuffer.Initialize(rockMesh);
	mRock.diffuseMapId = rockTextureId;
	mRock.transform.position = { 3.0f, GetGroundHeight(2.5f) + 0.2f, 2.5f };
	mRock.transform.scale = { 1.4f, 0.8f, 1.0f };
	mRock2.meshBuffer.Initialize(rockMesh);
	mRock2.diffuseMapId = TextureManager::Get()->LoadTexture("mountain/mountain_texture.jpg");
	mRock2.transform.position = { -3.5f, GetGroundHeight(1.5f) + 0.1f, 1.5f };
	mRock2.transform.scale = { 1.0f, 1.0f, 1.3f };
	mRock3.meshBuffer.Initialize(rockMesh);
	mRock3.diffuseMapId = TextureManager::Get()->LoadTexture("mountain/mountain_texture.jpg");
	mRock3.transform.position = { 1.2f, GetGroundHeight(-2.0f), -2.0f };
	mRock3.transform.scale = { 0.6f, 0.5f, 0.6f };

	// water grid: lots of small squares so the waves look smooth
	Mesh waterMesh = MeshBuilder::CreatePlane(160, 160, 0.1f);
	mWater.meshBuffer.Initialize(waterMesh);
	mWater.transform.position = { 0.0f, mWaterHeight, 2.0f };

	// Setup Effect
	std::filesystem::path shaderPath = L"../../Assets/Shaders/Standard.fx";
	mStandardEffect.Initialize(shaderPath);
	mStandardEffect.SetCamera(mCamera);
	mStandardEffect.SetDirectionalLight(mDirectionalLight);

	// Setup water
	mDepthEffect.Initialize();
	mDepthEffect.SetCamera(mCamera);

	GraphicsSystem* gs = GraphicsSystem::Get();
	const uint32_t screenWidth = gs->GetBackBufferWidth();
	const uint32_t screenHeight = gs->GetBackBufferHeight();
	mSceneTarget.Initialize(screenWidth, screenHeight, RenderTarget::Format::RGBA_U8);

	shaderPath = L"../../Assets/Shaders/Water.fx";
	mWaterEffect.Initialize(shaderPath);
	mWaterEffect.SetCamera(mCamera);
	mWaterEffect.SetDirectionalLight(mDirectionalLight);
	mWaterEffect.SetSceneTexture(mSceneTarget);
	mWaterEffect.SetDepthTexture(mDepthEffect.GetDepthMap(), mDepthEffect.GetMaxDepth());
	mWaterEffect.SetObjectCount(3);
}

void GameState::Terminate()
{
	mSceneTarget.Terminate();
	mWaterEffect.Terminate();
	mDepthEffect.Terminate();
	mWater.Terminate();
	mRock3.Terminate();
	mRock2.Terminate();
	mRock.Terminate();
	mGround.Terminate();
	mCharacter3.Terminate();
	mCharacter2.Terminate();
	mCharacter.Terminate();
	mStandardEffect.Terminate();
}

void GameState::Update(float deltaTime)
{
	UpdateCamera(deltaTime);

	// Bongo walks in a circle so you can see the ripples and foam follow him
	if (mWalk)
	{
		mWalkAngle += mWalkSpeed * deltaTime;
		const float x = cosf(mWalkAngle) * 1.5f;
		const float z = 1.0f + sinf(mWalkAngle) * 1.5f;
		mCharacter.transform.position = { x, GetGroundHeight(z), z };
		// face where he is walking (tangent of the circle)
		mCharacter.transform.rotation = Math::Quaternion::CreateFromAxisAngle(Math::Vector3::YAxis, -mWalkAngle);
	}

	mGround.transform.rotation = Math::Quaternion::CreateFromAxisAngle(Math::Vector3::XAxis, mGroundTilt);
	mWater.transform.position.y = mWaterHeight;

	// tell the water where the objects are (for the ripples)
	mWaterEffect.SetObject(0, mCharacter.transform.position, 0.3f);
	mWaterEffect.SetObject(1, mCharacter2.transform.position, 0.3f);
	mWaterEffect.SetObject(2, mCharacter3.transform.position, 0.3f);
	mWaterEffect.SetTime(Core::TimeUtil::GetTime());
}

void GameState::Render()
{
	// 1. depth of everything except the water, seen from the main camera
	mDepthEffect.Begin();
		mDepthEffect.Render(mCharacter);
		mDepthEffect.Render(mCharacter2);
		mDepthEffect.Render(mCharacter3);
		mDepthEffect.Render(mGround);
		mDepthEffect.Render(mRock);
		mDepthEffect.Render(mRock2);
		mDepthEffect.Render(mRock3);
	mDepthEffect.End();

	// 2. color of everything except the water, into a texture
	mSceneTarget.BeginRender();
		RenderScene();
	mSceneTarget.EndRender();

	// 3. the scene again, this time on screen (this also fills the screen's depth buffer)
	RenderScene();

	// 4. the water last. It reads the two textures, things in front of it still hide it
	if (mShowWater)
	{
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
		mStandardEffect.Render(mRock);
		mStandardEffect.Render(mRock2);
		mStandardEffect.Render(mRock3);
	mStandardEffect.End();
}

float GameState::GetGroundHeight(float z) const
{
	// the ground is rotated around x, so its height changes along z
	return -z * sinf(mGroundTilt);
}

void GameState::DebugUI()
{
	ImGui::Begin("Debug", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
		ImGui::Checkbox("Show Water", &mShowWater);
		ImGui::DragFloat("Water Height", &mWaterHeight, 0.01f, -2.0f, 3.0f);
		ImGui::Checkbox("Bongo Walks", &mWalk);
		ImGui::DragFloat("Walk Speed", &mWalkSpeed, 0.01f, 0.0f, 3.0f);
		if (!mWalk)
		{
			ImGui::DragFloat3("Bongo Position", &mCharacter.transform.position.x, 0.01f);
		}
		mWaterEffect.DebugUI();
		mDepthEffect.DebugUI();

		if (ImGui::CollapsingHeader("Scene Texture"))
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
