#pragma once

#include "ConstantBuffer.h"
#include "PixelShader.h"
#include "VertexShader.h"
#include "Sampler.h"
#include "BlendState.h"
#include "Color.h"
#include "TextureManager.h"

namespace BongoEngine::Graphics
{
	class Camera;
	class RenderObject;
	class Texture;
	struct DirectionalLight;

	// Draws the water grid on top of the scene.
	// VS: Gerstner waves + ripples around objects. PS: normal maps, light, refraction, deep color, foam.
	// Needs the scene color texture and the DepthEffect depth texture (both without the water).
	class WaterEffect
	{
	public:
		static constexpr int MaxWaves = 4;		// same as MaxWaves in Water.fx
		static constexpr int MaxObjects = 4;	// same as MaxObjects in Water.fx

		void Initialize(const std::filesystem::path& filePath);
		void Terminate();

		void Begin();
		void End();

		void Render(const RenderObject& renderObject);

		void DebugUI();

		void SetCamera(const Camera& camera);
		void SetDirectionalLight(const DirectionalLight& directionalLight);
		void SetTime(float time);
		void SetSceneTexture(const Texture& sceneTexture);
		void SetDepthTexture(const Texture& depthTexture, float maxDepth);

		// objects standing in the water (for ripples)
		void SetObject(int index, const Math::Vector3& position, float radius);
		void SetObjectCount(int count);

	private:
		// must match the TransformBuffer in Water.fx
		struct TransformData
		{
			Math::Matrix4 world;
			Math::Matrix4 view;
			Math::Matrix4 viewProj;	// waves are added in world space, then this goes to the screen
		};
		using TransformBuffer = TypedConstantBuffer<TransformData>;

		// must match the WaterBuffer in Water.fx (multiple of 16 bytes)
		struct WaterData
		{
			Color shallowColor = { 0.75f, 0.95f, 0.95f, 1.0f };
			Color deepColor = { 0.02f, 0.15f, 0.25f, 1.0f };
			Color skyColor = { 0.6f, 0.75f, 0.9f, 1.0f };
			Color foamColor = { 1.0f, 1.0f, 1.0f, 1.0f };
			Math::Vector4 waves[MaxWaves] =						// xy = direction, z = steepness (0-1), w = wavelength
			{
				{  1.0f,  0.3f, 0.20f, 4.0f },
				{ -0.4f,  1.0f, 0.15f, 2.5f },
				{  0.7f,  0.7f, 0.10f, 1.5f },
				{ -0.8f, -0.3f, 0.08f, 0.8f }
			};
			Math::Vector4 waveSpeeds = { 1.0f, 0.8f, 1.2f, 0.6f };	// one speed per wave
			Math::Vector4 objects[MaxObjects] = {};					// xyz = position, w = radius

			float time = 0.0f;
			int waveCount = MaxWaves;
			int objectCount = 0;
			int viewMode = 0;

			float normalMapScale = 0.25f;
			float normalMapStrength = 0.3f;
			float normalScrollSpeed = 0.05f;
			float shininess = 80.0f;

			float fresnelPower = 4.0f;
			float refractionStrength = 0.03f;
			float depthRange = 1.5f;
			float maxDepth = 50.0f;

			float foamDepth = 0.15f;
			float crestFoamHeight = 0.16f;
			float foamNoiseScale = 4.0f;
			float foamAmount = 1.0f;

			float rippleStrength = 0.035f;
			float rippleFrequency = 8.0f;
			float rippleSpeed = 4.0f;
			float rippleFadeDistance = 1.5f;
		};
		using WaterBuffer = TypedConstantBuffer<WaterData>;

		// must match the LightBuffer in Water.fx
		struct LightData
		{
			Color ambient;
			Color diffuse;
			Color specular;
			Math::Vector3 direction;
			float lightPadding = 0.0f;
			Math::Vector3 cameraPosition;
			float cameraPadding = 0.0f;
		};
		using LightBuffer = TypedConstantBuffer<LightData>;

		TransformBuffer mTransformBuffer;
		WaterBuffer mWaterBuffer;
		LightBuffer mLightBuffer;
		WaterData mWaterData;

		VertexShader mVertexShader;
		PixelShader mPixelShader;
		Sampler mWrapSampler;
		Sampler mClampSampler;
		BlendState mBlendState;
		TextureId mNormalMapId = 0;

		const Camera* mCamera = nullptr;
		const DirectionalLight* mDirectionalLight = nullptr;
		const Texture* mSceneTexture = nullptr;
		const Texture* mDepthTexture = nullptr;
	};
}
