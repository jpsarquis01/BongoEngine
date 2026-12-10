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
	void RenderScene();

	BongoEngine::Graphics::Camera mCamera;
	BongoEngine::Graphics::DirectionalLight mDirectionalLight;
	BongoEngine::Graphics::StandardEffect mStandardEffect;
	BongoEngine::Graphics::RenderGroup mCharacter;
	BongoEngine::Graphics::RenderGroup mCharacter2;
	BongoEngine::Graphics::RenderGroup mCharacter3;
	BongoEngine::Graphics::RenderObject mGround;

	// water
	BongoEngine::Graphics::DepthEffect mDepthEffect;	// camera depth texture (for foam + deep color later)
	BongoEngine::Graphics::WaterEffect mWaterEffect;
	BongoEngine::Graphics::RenderObject mWater;			// the grid the waves will move
	BongoEngine::Graphics::RenderTarget mSceneTarget;	// scene color texture (for refraction later)

	float mWaterHeight = 0.5f;	// models stand at y = 0, so their feet are in the water
	bool mShowWater = true;
};
