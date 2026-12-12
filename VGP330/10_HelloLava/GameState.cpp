#include "GameState.h"

using namespace BongoEngine;
using namespace BongoEngine::Graphics;
using namespace BongoEngine::Input;

void GameState::Initialize()
{
	// Setup camera
	mCamera.SetPosition({ 0.0f, 5.0f, -9.0f });
	mCamera.SetLookAt({ 0.0f, 0.0f, 0.0f });

	// Setup directional light
	mDirectionalLight.direction = Math::Normalize({ 1.0f, -1.0f, 1.0f });
	mDirectionalLight.ambient = { 0.3f, 0.3f, 0.3f, 1.0f };
	mDirectionalLight.diffuse = { 0.7f, 0.7f, 0.7f, 1.0f };
	mDirectionalLight.specular = { 0.9f, 0.9f, 0.9f, 1.0f };

	// two Bongos standing on rocks next to the lava
	mCharacter.Initialize(L"Character01/Bongo.model");
	mCharacter.transform.position = { -2.0f, 0.4f, -3.0f };

	mCharacter2.Initialize(L"Character01/Bongo2.model");
	mCharacter2.transform.position = { 1.5f, 0.4f, 3.0f };

	Mesh rockMesh = MeshBuilder::CreateSphere(30, 30, 1.0f);
	mRock.meshBuffer.Initialize(rockMesh);
	mRock.diffuseMapId = TextureManager::Get()->LoadTexture("mountain/mountain_texture.jpg");
	mRock.transform.position = { -2.0f, -0.1f, -3.0f };
	mRock.transform.scale = { 1.2f, 0.5f, 1.0f };
	mRock2.meshBuffer.Initialize(rockMesh);
	mRock2.diffuseMapId = TextureManager::Get()->LoadTexture("mountain/mountain_texture.jpg");
	mRock2.transform.position = { 1.5f, -0.1f, 3.0f };
	mRock2.transform.scale = { 1.0f, 0.5f, 1.2f };

	Mesh groundMesh = MeshBuilder::CreatePlane(20, 20, 1.0f);
	mGround.meshBuffer.Initialize(groundMesh);
	mGround.diffuseMapId = TextureManager::Get()->LoadTexture("terrain/dirt_seamless.jpg");
	mGround.transform.position = { 0.0f, -0.05f, 0.0f };

	// water on the right side, its left edge follows the lava's "Water Edge X"
	Mesh waterMesh = MeshBuilder::CreatePlane(10, 10, 0.5f);
	mWater.meshBuffer.Initialize(waterMesh);
	mWater.diffuseMapId = TextureManager::Get()->LoadTexture("water/water_texture.jpg");

	// lava pool: fine grid so it can bubble
	Mesh lavaMesh = MeshBuilder::CreatePlane(80, 120, 0.1f);
	mLava.meshBuffer.Initialize(lavaMesh);

	// Setup effects
	std::filesystem::path shaderPath = L"../../Assets/Shaders/Standard.fx";
	mStandardEffect.Initialize(shaderPath);
	mStandardEffect.SetCamera(mCamera);
	mStandardEffect.SetDirectionalLight(mDirectionalLight);

	shaderPath = L"../../Assets/Shaders/Lava.fx";
	mLavaEffect.Initialize(shaderPath);
	mLavaEffect.SetCamera(mCamera);
	mLavaEffect.SetDirectionalLight(mDirectionalLight);

	GraphicsSystem* gs = GraphicsSystem::Get();
	const uint32_t screenWidth = gs->GetBackBufferWidth();
	const uint32_t screenHeight = gs->GetBackBufferHeight();
	mSceneTarget.Initialize(screenWidth, screenHeight, RenderTarget::Format::RGBA_U8);
	mGlowTarget.Initialize(screenWidth, screenHeight, RenderTarget::Format::RGBA_U8);

	MeshPX screenQuad = MeshBuilder::CreateScreenQuadPX();
	mScreenQuad.meshBuffer.Initialize(screenQuad);

	mGaussianBlurEffect.Initialize();
	mGaussianBlurEffect.SetSourceTexture(mGlowTarget);

	shaderPath = L"../../Assets/Shaders/HeatHaze.fx";
	mHeatHazeEffect.Initialize(shaderPath);
	mHeatHazeEffect.SetSceneTexture(mSceneTarget);
	mHeatHazeEffect.SetBlurredGlowTexture(mGaussianBlurEffect.GetResultTexture());
	mHeatHazeEffect.SetGlowTexture(mGlowTarget);
}

void GameState::Terminate()
{
	mHeatHazeEffect.Terminate();
	mGaussianBlurEffect.Terminate();
	mScreenQuad.Terminate();
	mGlowTarget.Terminate();
	mSceneTarget.Terminate();
	mLavaEffect.Terminate();
	mLava.Terminate();
	mWater.Terminate();
	mGround.Terminate();
	mRock2.Terminate();
	mRock.Terminate();
	mCharacter2.Terminate();
	mCharacter.Terminate();
	mStandardEffect.Terminate();
}

void GameState::Update(float deltaTime)
{
	UpdateCamera(deltaTime);

	const float time = Core::TimeUtil::GetTime();
	mLavaEffect.SetTime(time);
	mHeatHazeEffect.SetTime(time);

	// water plane starts at the water edge (plane is 5 wide, so its center is edge + 2.5)
	mWater.transform.position = { mLavaEffect.GetWaterEdge() + 2.5f, 0.03f, 0.0f };
}

void GameState::Render()
{
	// 1. scene + lava into a texture
	mSceneTarget.BeginRender();
		RenderObjects();
		mLavaEffect.Begin(LavaEffect::Pass::Surface);
			mLavaEffect.Render(mLava);
		mLavaEffect.End();
	mSceneTarget.EndRender();

	// 2. glow texture: only the hot lava. Everything else is black so it blocks the glow behind it
	mGlowTarget.BeginRender(Colors::Black);
		mLavaEffect.Begin(LavaEffect::Pass::Glow);
			mLavaEffect.RenderBlocker(mCharacter);
			mLavaEffect.RenderBlocker(mCharacter2);
			mLavaEffect.RenderBlocker(mRock);
			mLavaEffect.RenderBlocker(mRock2);
			mLavaEffect.RenderBlocker(mWater);
			mLavaEffect.Render(mLava);
		mLavaEffect.End();
	mGlowTarget.EndRender();

	// 3. blur the glow (same GaussianBlur as demo 06)
	mGaussianBlurEffect.Begin();
		mGaussianBlurEffect.Render(mScreenQuad);
	mGaussianBlurEffect.End();

	// 4. to the screen: scene + blurred glow, wobbling where it's hot
	mHeatHazeEffect.Begin();
		mHeatHazeEffect.Render(mScreenQuad);
	mHeatHazeEffect.End();
}

void GameState::RenderObjects()
{
	mStandardEffect.Begin();
		mStandardEffect.Render(mCharacter);
		mStandardEffect.Render(mCharacter2);
		mStandardEffect.Render(mRock);
		mStandardEffect.Render(mRock2);
		mStandardEffect.Render(mGround);
		mStandardEffect.Render(mWater);
	mStandardEffect.End();
}

void GameState::DebugUI()
{
	ImGui::Begin("Debug", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
		mLavaEffect.DebugUI();
		mHeatHazeEffect.DebugUI();
		mGaussianBlurEffect.DebugUI();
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
