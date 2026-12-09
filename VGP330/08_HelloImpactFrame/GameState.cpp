#include "GameState.h"
#include <cmath>

using namespace BongoEngine;
using namespace BongoEngine::Graphics;
using namespace BongoEngine::Input;

void GameState::Initialize()
{
	// Setup camera
	mCamera.SetPosition({ 0.0f, 2.0f, -6.0f });
	mCamera.SetLookAt({ 0.0f, 1.0f, 0.0f });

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

	// Setup Effect
	std::filesystem::path shaderPath = L"../../Assets/Shaders/Standard.fx";
	mStandardEffect.Initialize(shaderPath);
	mStandardEffect.SetCamera(mCamera);
	mStandardEffect.SetDirectionalLight(mDirectionalLight);

	// Setup impact frame
	shaderPath = L"../../Assets/Shaders/ImpactFrame.fx";
	mImpactFrameEffect.Initialize(shaderPath);

	MeshPX screenQuad = MeshBuilder::CreateScreenQuadPX();
	mScreenQuad.meshBuffer.Initialize(screenQuad);

	GraphicsSystem* gs = GraphicsSystem::Get();
	const uint32_t screenWidth = gs->GetBackBufferWidth();
	const uint32_t screenHeight = gs->GetBackBufferHeight();
	mSceneTarget.Initialize(screenWidth, screenHeight, RenderTarget::Format::RGBA_U8);
	mMaskTarget.Initialize(screenWidth, screenHeight, RenderTarget::Format::RGBA_U8);
	mInkTarget.Initialize(screenWidth, screenHeight, RenderTarget::Format::RGBA_U8);
	mBurstTarget.Initialize(screenWidth, screenHeight, RenderTarget::Format::RGBA_U8);
}

void GameState::Terminate()
{
	mBurstTarget.Terminate();
	mInkTarget.Terminate();
	mMaskTarget.Terminate();
	mSceneTarget.Terminate();
	mScreenQuad.Terminate();
	mImpactFrameEffect.Terminate();
	mGround.Terminate();
	mCharacter3.Terminate();
	mCharacter2.Terminate();
	mCharacter.Terminate();
	mStandardEffect.Terminate();
}

void GameState::Update(float deltaTime)
{
	UpdateCamera(deltaTime);

	// space or the ImGui button starts a short impact burst
	if (InputSystem::Get()->IsKeyPressed(KeyCode::SPACE))
	{
		mImpactTimer = mImpactDuration;
	}
	if (mImpactTimer > 0.0f)
	{
		mImpactTimer -= deltaTime;
	}
}

void GameState::Render()
{
	const bool impactActive = mImpactEnabled || mImpactTimer > 0.0f;
	if (!impactActive)
	{
		// normal view, no render targets needed
		RenderScene();
		return;
	}

	// 1. scene into a texture
	mSceneTarget.BeginRender();
		RenderScene();
	mSceneTarget.EndRender();

	// 2. characters only, background alpha 0 so the shader knows what is character
	mMaskTarget.BeginRender({ 0.0f, 0.0f, 0.0f, 0.0f });
		mStandardEffect.Begin();
			mStandardEffect.Render(mCharacter);
			mStandardEffect.Render(mCharacter2);
			mStandardEffect.Render(mCharacter3);
		mStandardEffect.End();
	mMaskTarget.EndRender();

	// 3. the impact frame passes
	RenderImpactFrame();
}

void GameState::RenderScene()
{
	SimpleDraw::AddGroundPlane(20.0f, Colors::LightGray);
	SimpleDraw::Render(mCamera);

	mStandardEffect.Begin();
		mStandardEffect.Render(mCharacter);
		mStandardEffect.Render(mCharacter2);
		mStandardEffect.Render(mCharacter3);
		mStandardEffect.Render(mGround);
	mStandardEffect.End();
}

void GameState::RenderImpactFrame()
{
	// time for the noise, snapped to 12 fps so it jumps like hand drawn frames
	float time = Core::TimeUtil::GetTime();
	if (mOnTwos)
	{
		time = floorf(time * 12.0f) / 12.0f;
	}

	// timing of the triggered burst: white flash first, then black/white flips
	float flash = 0.0f;
	bool invert = mInvert;
	if (mImpactTimer > 0.0f)
	{
		const float elapsed = mImpactDuration - mImpactTimer;
		if (elapsed < mFlashTime)
		{
			flash = 1.0f;
		}
		const int flipCount = static_cast<int>(elapsed / mFlipSpeed);
		if (flipCount % 2 == 1)
		{
			invert = !invert;
		}
	}
	mImpactFrameEffect.SetTime(time);
	mImpactFrameEffect.SetFlash(flash);
	mImpactFrameEffect.SetInvert(invert);

	// pass 1: ink (scene + mask -> black and white)
	mInkTarget.BeginRender();
		mImpactFrameEffect.SetMode(ImpactFrameEffect::Mode::Ink);
		mImpactFrameEffect.SetTexture(&mSceneTarget, 0);
		mImpactFrameEffect.SetTexture(&mMaskTarget, 1);
		mImpactFrameEffect.Begin();
			mImpactFrameEffect.Render(mScreenQuad);
		mImpactFrameEffect.End();
	mInkTarget.EndRender();

	// pass 2: burst (speed lines + ink splash)
	mBurstTarget.BeginRender();
		mImpactFrameEffect.SetMode(ImpactFrameEffect::Mode::Burst);
		mImpactFrameEffect.SetTexture(&mInkTarget, 0);
		mImpactFrameEffect.SetTexture(nullptr, 1);
		mImpactFrameEffect.Begin();
			mImpactFrameEffect.Render(mScreenQuad);
		mImpactFrameEffect.End();
	mBurstTarget.EndRender();

	// pass 3: composite to the screen (palette, flash, invert, outline)
	// or show one of the layers full screen to see how it is built
	const RenderTarget* viewTargets[] = { &mBurstTarget, &mSceneTarget, &mMaskTarget, &mInkTarget, &mBurstTarget };
	mImpactFrameEffect.SetMode(mViewPass == 0 ? ImpactFrameEffect::Mode::Composite : ImpactFrameEffect::Mode::None);
	mImpactFrameEffect.SetTexture(viewTargets[mViewPass], 0);
	mImpactFrameEffect.Begin();
		mImpactFrameEffect.Render(mScreenQuad);
	mImpactFrameEffect.End();
}

void GameState::DebugUI()
{
	ImGui::Begin("Debug", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
	if (ImGui::CollapsingHeader("Impact Frame", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Checkbox("Impact Frame On", &mImpactEnabled);
		if (ImGui::Button("Trigger (Space)"))
		{
			mImpactTimer = mImpactDuration;
		}
		ImGui::DragFloat("Duration", &mImpactDuration, 0.01f, 0.1f, 2.0f);
		ImGui::DragFloat("Flash Time", &mFlashTime, 0.01f, 0.0f, 0.5f);
		ImGui::DragFloat("Flip Speed", &mFlipSpeed, 0.01f, 0.02f, 0.5f);
		ImGui::Checkbox("Invert", &mInvert);
		ImGui::Checkbox("On Twos (12 fps)", &mOnTwos);

		// look at one layer at a time, full screen
		const char* viewNames[] = { "Final", "Scene", "Mask", "Ink (pass 1)", "Burst (pass 2)" };
		ImGui::Combo("View Layer", &mViewPass, viewNames, static_cast<int>(std::size(viewNames)));

		// small previews of each pass
		ImGui::Text("Scene / Mask / Ink / Burst");
		ImGui::Image(mSceneTarget.GetRawData(), { 96, 54 });
		ImGui::SameLine();
		ImGui::Image(mMaskTarget.GetRawData(), { 96, 54 });
		ImGui::SameLine();
		ImGui::Image(mInkTarget.GetRawData(), { 96, 54 });
		ImGui::SameLine();
		ImGui::Image(mBurstTarget.GetRawData(), { 96, 54 });
	}
	mImpactFrameEffect.DebugUI();

	if (ImGui::CollapsingHeader("Light"))
	{
		if (ImGui::DragFloat3("Direction", &mDirectionalLight.direction.x, 0.01f))
		{
			mDirectionalLight.direction = Math::Normalize(mDirectionalLight.direction);
		}
		ImGui::ColorEdit4("Ambient##Light", &mDirectionalLight.ambient.r);
		ImGui::ColorEdit4("Diffuse##Light", &mDirectionalLight.diffuse.r);
		ImGui::ColorEdit4("Specular##Light", &mDirectionalLight.specular.r);
	}
	mStandardEffect.DebugUI();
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
