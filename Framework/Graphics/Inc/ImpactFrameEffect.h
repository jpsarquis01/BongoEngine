#pragma once
#include "ConstantBuffer.h"
#include "PixelShader.h"
#include "VertexShader.h"
#include "Sampler.h"
#include "Color.h"

namespace BongoEngine::Graphics
{
	class RenderObject;
	class Texture;

	// Anime style impact frame, done in 3 fullscreen passes:
	// Ink (flat tones) -> Burst (lines + ink splash) -> Composite (palette, flash, invert, outline)
	class ImpactFrameEffect
	{
	public:
		enum class Mode
		{
			None,		// just draws texture 0
			Ink,		// t0 scene, t1 character mask
			Burst,		// t0 ink result
			Composite	// t0 burst result
		};

		enum class LineStyle
		{
			Radial,		// tunnel lines from the hit point
			Speed,		// parallel dashes in one direction
			Aura,		// dark flames coming off the characters
			Contours	// wavy rings that copy the characters' shape
		};

		void Initialize(const std::filesystem::path& filePath);
		void Terminate();

		void Begin();
		void End();

		void Render(const RenderObject& renderObject);

		void SetTexture(const Texture* texture, uint32_t slot = 0);
		void SetMode(Mode mode);

		// set by the GameState every frame
		void SetTime(float time);
		void SetFlash(float flash);
		void SetInvert(bool invert);

		void DebugUI();

	private:
		void ApplyPalettePreset(int preset);

		// must match the ImpactFrameBuffer in ImpactFrame.fx (multiple of 16 bytes)
		struct ImpactFrameData
		{
			int mode = 0;
			float time = 0.0f;
			float aspect = 1.0f;
			int lineStyle = 0;

			float hitPointX = 0.5f;
			float hitPointY = 0.5f;
			float lineCount = 180.0f;
			float lineStrength = 0.35f;

			float splashSize = 0.25f;
			float blobAmount = 0.25f;
			float outlineSize = 3.0f;
			float shake = 0.0f;

			float flash = 0.0f;
			float invert = 0.0f;
			float texelSizeX = 0.0f;
			float texelSizeY = 0.0f;

			float thresholdDark = 0.3f;
			float thresholdLight = 0.6f;
			float edgeThreshold = 0.15f;
			float lineAngle = 0.0f;

			float auraSize = 0.15f;
			float ringCount = 6.0f;
			float usePosterize = 1.0f;
			float useEdgeLines = 1.0f;

			float useLines = 1.0f;
			float useSplash = 1.0f;
			float useBlobs = 1.0f;
			float useOutline = 1.0f;

			float useAccentLines = 1.0f;
			float usePalette = 1.0f;
			float padding0 = 0.0f;
			float padding1 = 0.0f;

			Color shadowColor = Colors::Black;
			Color midColor = Colors::Gray;
			Color paperColor = Colors::White;
			Color accentColor = Colors::Red;
		};

		using ImpactFrameBuffer = TypedConstantBuffer<ImpactFrameData>;
		ImpactFrameBuffer mImpactFrameBuffer;

		VertexShader mVertexShader;
		PixelShader mPixelShader;
		Sampler mSampler;
		std::array<const Texture*, 4> mTextures = {};

		Mode mMode = Mode::None;

		// values from the game state
		float mTime = 0.0f;
		float mFlash = 0.0f;
		bool mInvert = false;

		// Debug ui settings
		// ink
		bool mUsePosterize = true;
		float mThresholdDark = 0.3f;
		float mThresholdLight = 0.6f;
		bool mUseEdgeLines = true;
		float mEdgeThreshold = 0.15f;

		// lines
		bool mUseLines = true;
		LineStyle mLineStyle = LineStyle::Radial;
		float mHitPoint[2] = { 0.5f, 0.45f };
		float mLineCount = 180.0f;
		float mLineStrength = 0.35f;
		float mLineAngle = 0.0f;
		float mAuraSize = 0.15f;
		float mRingCount = 6.0f;

		// splash
		bool mUseSplash = true;
		float mSplashSize = 0.25f;
		bool mUseBlobs = true;
		float mBlobAmount = 0.25f;

		// composite
		bool mUsePalette = true;
		int mPalettePreset = 0;
		Color mShadowColor = Colors::Black;
		Color mMidColor = Colors::Gray;
		Color mPaperColor = Colors::White;
		Color mAccentColor = Colors::Red;
		bool mUseAccentLines = true;
		bool mUseOutline = true;
		float mOutlineSize = 3.0f;
		float mShake = 0.004f;
	};
}
