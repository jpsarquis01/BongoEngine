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
	float GetGroundHeight(float z) const;

	BongoEngine::Graphics::Camera mCamera;
	BongoEngine::Graphics::DirectionalLight mDirectionalLight;
	BongoEngine::Graphics::StandardEffect mStandardEffect;
	BongoEngine::Graphics::RenderGroup mCharacter;
	BongoEngine::Graphics::RenderGroup mCharacter2;
	BongoEngine::Graphics::RenderGroup mCharacter3;
	BongoEngine::Graphics::RenderObject mGround;	// tilted: shore in front, deep in the back
	BongoEngine::Graphics::RenderObject mRock;
	BongoEngine::Graphics::RenderObject mRock2;
	BongoEngine::Graphics::RenderObject mRock3;

	// water
	BongoEngine::Graphics::DepthEffect mDepthEffect;	// camera depth texture (foam + deep color)
	BongoEngine::Graphics::WaterEffect mWaterEffect;
	BongoEngine::Graphics::RenderObject mWater;			// the grid the waves move
	BongoEngine::Graphics::RenderTarget mSceneTarget;	// scene color texture (refraction)

	float mGroundTilt = 0.1f;	// radians
	float mWaterHeight = 0.5f;	// models stand at y = 0, so their feet are in the water
	bool mShowWater = true;
	bool mWalk = true;			// Bongo walks in a circle to show the ripples follow it
	float mWalkAngle = 0.0f;
	float mWalkSpeed = 0.5f;
};
