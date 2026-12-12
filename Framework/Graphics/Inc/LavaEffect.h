#pragma once

#include "ConstantBuffer.h"
#include "PixelShader.h"
#include "VertexShader.h"
#include "Color.h"

namespace BongoEngine::Graphics
{
	class Camera;
	class RenderObject;
	class RenderGroup;
	struct DirectionalLight;

	// Lava surface: flow noise, Voronoi crust, 5 cooling states, obsidian near the water.
	// Used twice per frame:
	//   Pass::Surface -> the lava color, drawn into the scene
	//   Pass::Glow    -> only the glowing parts, drawn into the glow texture for the bloom.
	//                    Other objects are drawn black (RenderBlocker) so they hide the glow behind them.
	class LavaEffect
	{
	public:
		enum class Pass
		{
			Surface,
			Glow
		};

		void Initialize(const std::filesystem::path& filePath);
		void Terminate();

		void Begin(Pass pass = Pass::Surface);
		void End();

		void Render(const RenderObject& renderObject);			// the lava plane
		void RenderBlocker(const RenderObject& renderObject);	// any other object, drawn black (glow pass)
		void RenderBlocker(const RenderGroup& renderGroup);

		void DebugUI();

		void SetCamera(const Camera& camera);
		void SetDirectionalLight(const DirectionalLight& directionalLight);
		void SetTime(float time);
		float GetWaterEdge() const;

	private:
		void UpdateTransform(const Math::Matrix4& matWorld);

		// must match the TransformBuffer in Lava.fx
		struct TransformData
		{
			Math::Matrix4 world;
			Math::Matrix4 viewProj;
		};
		using TransformBuffer = TypedConstantBuffer<TransformData>;

		// must match the LavaBuffer in Lava.fx (multiple of 16 bytes)
		struct LavaData
		{
			Color crustColor = { 0.12f, 0.08f, 0.07f, 1.0f };
			Color redColor = { 0.7f, 0.05f, 0.0f, 1.0f };
			Color orangeColor = { 1.0f, 0.4f, 0.0f, 1.0f };
			Color yellowColor = { 1.0f, 0.9f, 0.3f, 1.0f };
			Color obsidianColor = { 0.04f, 0.02f, 0.06f, 1.0f };

			float time = 0.0f;
			float cool = 0.0f;
			float coolDistance = 10.0f;
			float flowSpeed = 0.3f;

			float flowScale = 0.6f;
			float crustScale = 1.5f;
			float crackSize = 0.12f;
			float glowStrength = 1.0f;

			float bubbleHeight = 0.1f;
			float sourceX = -5.5f;
			float sourceZ = 0.0f;
			float waterEdgeX = 4.0f;

			float contactSize = 1.0f;
			float shininess = 120.0f;
			int passMode = 0;	// 0 normal, 1 glow, 2 blocker
			int viewMode = 0;
		};
		using LavaBuffer = TypedConstantBuffer<LavaData>;

		// must match the LightBuffer in Lava.fx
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
		LavaBuffer mLavaBuffer;
		LightBuffer mLightBuffer;
		LavaData mLavaData;

		VertexShader mVertexShader;
		PixelShader mPixelShader;

		const Camera* mCamera = nullptr;
		const DirectionalLight* mDirectionalLight = nullptr;
		Pass mPass = Pass::Surface;
	};
}
