#pragma once
#include <BongoEngine/Inc/BongoEngine.h>

class GameState : public BongoEngine::AppState
{
public:
	void Initialize() override;
	void Terminate() override;
	void Update(float deltaTime) override;
	void Render() override;
	void DebugUI() override;

private:
	void UpdateCamera(float deltaTime);
	void RenderObjects();

	BongoEngine::Graphics::Camera mCamera;
	BongoEngine::Graphics::DirectionalLight mDirectionalLight;
	BongoEngine::Graphics::StandardEffect mStandardEffect;
	BongoEngine::Graphics::RenderGroup mCharacter;
	BongoEngine::Graphics::RenderGroup mCharacter2;
	BongoEngine::Graphics::RenderObject mGround;
	BongoEngine::Graphics::RenderObject mWater;		// simple water plane, the obsidian forms at its edge
	BongoEngine::Graphics::RenderObject mRock;
	BongoEngine::Graphics::RenderObject mRock2;

	// lava
	BongoEngine::Graphics::LavaEffect mLavaEffect;
	BongoEngine::Graphics::GaussianBlurEffect mGaussianBlurEffect;
	BongoEngine::Graphics::HeatHazeEffect mHeatHazeEffect;
	BongoEngine::Graphics::RenderObject mLava;			// the lava plane
	BongoEngine::Graphics::RenderObject mScreenQuad;
	BongoEngine::Graphics::RenderTarget mSceneTarget;	// scene + lava
	BongoEngine::Graphics::RenderTarget mGlowTarget;	// only the glowing parts of the lava
};
