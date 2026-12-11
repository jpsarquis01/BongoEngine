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
	// Step 1: flat see-through color.
	// Step 2: Gerstner waves in the vertex shader. Lighting, refraction and foam come in the next steps.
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
		static constexpr int MaxWaves = 4;	// same as MaxWaves in Water.fx

		// must match the TransformBuffer in Water.fx
		struct TransformData
		{
			Math::Matrix4 world;
			Math::Matrix4 viewProj;	// waves are added in world space, then this goes to the screen
		};
		using TransformBuffer = TypedConstantBuffer<TransformData>;

		// must match the WaterBuffer in Water.fx (multiple of 16 bytes)
		struct WaterData
		{
			Color waterColor = { 0.1f, 0.4f, 0.6f, 0.6f };	// alpha = how see-through
			Math::Vector4 waves[MaxWaves] =					// xy = direction, z = steepness (0-1), w = wavelength
			{
				{  1.0f,  0.3f, 0.25f, 4.0f },
				{ -0.4f,  1.0f, 0.20f, 2.5f },
				{  0.7f,  0.7f, 0.15f, 1.5f },
				{ -0.8f, -0.3f, 0.10f, 0.8f }
			};
			Math::Vector4 waveSpeeds = { 1.0f, 0.8f, 1.2f, 0.6f };	// one speed per wave
			float time = 0.0f;
			int waveCount = MaxWaves;
			int showNormals = 0;
			float padding = 0.0f;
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
