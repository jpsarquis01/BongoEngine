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

	BongoEngine::Graphics::Camera mCamera;
	BongoEngine::Graphics::DirectionalLight mDirectionalLight;
	BongoEngine::Graphics::StandardEffect mStandardEffect;
	BongoEngine::Graphics::RenderGroup mCharacter;
	BongoEngine::Graphics::RenderGroup mCharacter2;
	BongoEngine::Graphics::RenderGroup mCharacter3;
	BongoEngine::Graphics::RenderObject mGround;

	BongoEngine::Graphics::RenderTarget mRenderTarget;
	BongoEngine::Graphics::PostProcessingEffect mPostProcessingEffect;
	BongoEngine::Graphics::RenderObject mScreenQuad;
	BongoEngine::Graphics::GaussianBlurEffect mGaussianBlurEffect;
	BongoEngine::Graphics::RenderTarget mBloomRenderTarget;
};
