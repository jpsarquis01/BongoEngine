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
	void RenderImpactFrame();

	BongoEngine::Graphics::Camera mCamera;
	BongoEngine::Graphics::DirectionalLight mDirectionalLight;
	BongoEngine::Graphics::StandardEffect mStandardEffect;
	BongoEngine::Graphics::RenderGroup mCharacter;
	BongoEngine::Graphics::RenderGroup mCharacter2;
	BongoEngine::Graphics::RenderGroup mCharacter3;
	BongoEngine::Graphics::RenderObject mGround;

	// impact frame
	BongoEngine::Graphics::ImpactFrameEffect mImpactFrameEffect;
	BongoEngine::Graphics::RenderObject mScreenQuad;
	BongoEngine::Graphics::RenderTarget mSceneTarget;	// normal scene
	BongoEngine::Graphics::RenderTarget mMaskTarget;	// characters only (alpha = 1)
	BongoEngine::Graphics::RenderTarget mInkTarget;		// pass 1 result
	BongoEngine::Graphics::RenderTarget mBurstTarget;	// pass 2 result

	bool mImpactEnabled = false;	// ImGui checkbox, filter always on
	float mImpactDuration = 0.4f;	// how long the triggered burst lasts
	float mImpactTimer = 0.0f;		// > 0 while a triggered burst is playing
	float mFlashTime = 0.05f;		// white flash at the start of the burst
	float mFlipSpeed = 0.08f;		// black/white flips every this many seconds during the burst
	bool mInvert = false;
	bool mOnTwos = true;			// animate at 12 fps like hand drawn anime
	int mViewPass = 0;				// 0 final, 1 scene, 2 mask, 3 ink, 4 burst (full screen)
};
