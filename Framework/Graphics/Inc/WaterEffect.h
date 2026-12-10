#pragma once

#include "ConstantBuffer.h"
#include "PixelShader.h"
#include "VertexShader.h"
#include "Sampler.h"
#include "BlendState.h"
#include "Color.h"

namespace BongoEngine::Graphics
{
	class Camera;
	class RenderObject;

	// Draws the water grid on top of the scene.
	// Step 1: flat see-through color. Waves, lighting, refraction and foam come in the next steps.
	class WaterEffect
	{
	public:
		void Initialize(const std::filesystem::path& filePath);
		void Terminate();

		void Begin();
		void End();

		void Render(const RenderObject& renderObject);

		void DebugUI();

		void SetCamera(const Camera& camera);
		void SetTime(float time);

	private:
		// must match the TransformBuffer in Water.fx
		struct TransformData
		{
			Math::Matrix4 wvp;
			Math::Matrix4 world;
		};
		using TransformBuffer = TypedConstantBuffer<TransformData>;

		// must match the WaterBuffer in Water.fx (multiple of 16 bytes)
		struct WaterData
		{
			Color waterColor = { 0.1f, 0.4f, 0.6f, 0.6f };	// alpha = how see-through
			float time = 0.0f;
			float padding[3] = {};
		};
		using WaterBuffer = TypedConstantBuffer<WaterData>;

		TransformBuffer mTransformBuffer;
		WaterBuffer mWaterBuffer;
		WaterData mWaterData;

		VertexShader mVertexShader;
		PixelShader mPixelShader;
		Sampler mSampler;
		BlendState mBlendState;

		const Camera* mCamera = nullptr;
	};
}
