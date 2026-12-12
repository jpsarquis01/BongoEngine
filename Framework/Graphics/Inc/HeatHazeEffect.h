#pragma once

#include "ConstantBuffer.h"
#include "PixelShader.h"
#include "VertexShader.h"
#include "Sampler.h"

namespace BongoEngine::Graphics
{
	class RenderObject;
	class Texture;

	// Fullscreen pass after the lava: adds the blurred glow (bloom)
	// and wobbles the screen where it's hot (heat haze).
	// t0 = scene, t1 = blurred glow (GaussianBlur result), t2 = glow before blur
	class HeatHazeEffect
	{
	public:
		void Initialize(const std::filesystem::path& filePath);
		void Terminate();

		void Begin();
		void End();

		void Render(const RenderObject& renderObject);	// the screen quad

		void DebugUI();

		void SetSceneTexture(const Texture& texture);
		void SetBlurredGlowTexture(const Texture& texture);
		void SetGlowTexture(const Texture& texture);
		void SetTime(float time);

	private:
		// must match the HeatHazeBuffer in HeatHaze.fx
		struct HeatHazeData
		{
			float time = 0.0f;
			float hazeStrength = 0.02f;
			float hazeScale = 12.0f;
			float hazeSpeed = 0.6f;

			float glowIntensity = 1.5f;
			float hazeLift = 0.03f;
			int viewLayer = 0;
			float padding = 0.0f;
		};
		using HeatHazeBuffer = TypedConstantBuffer<HeatHazeData>;

		HeatHazeBuffer mHeatHazeBuffer;
		HeatHazeData mHeatHazeData;

		VertexShader mVertexShader;
		PixelShader mPixelShader;
		Sampler mSampler;

		const Texture* mSceneTexture = nullptr;
		const Texture* mBlurredGlowTexture = nullptr;
		const Texture* mGlowTexture = nullptr;
	};
}
