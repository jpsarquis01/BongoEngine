#pragma once

#include "ConstantBuffer.h"
#include "PixelShader.h"
#include "VertexShader.h"
#include "RenderTarget.h"

namespace BongoEngine::Graphics
{
	class Camera;
	class RenderObject;
	class RenderGroup;

	// Like the ShadowEffect, but from the main camera.
	// Writes how far each pixel is from the camera into a float texture,
	// so the water can compare its own depth with what is behind it.
	class DepthEffect
	{
	public:
		void Initialize();
		void Terminate();

		void Begin();
		void End();

		void Render(const RenderObject& renderObject);
		void Render(const RenderGroup& renderGroup);

		void DebugUI();

		void SetCamera(const Camera& camera);
		const Texture& GetDepthMap() const;
		float GetMaxDepth() const;

	private:
		// must match the TransformBuffer in Depth.fx
		struct TransformData
		{
			Math::Matrix4 wvp;
			Math::Matrix4 wv;		// world * view, to get the distance from the camera
			float maxDepth = 50.0f;	// depth is divided by this so it fits in 0-1
			float padding[3] = {};
		};
		using TransformBuffer = TypedConstantBuffer<TransformData>;
		TransformBuffer mTransformBuffer;

		VertexShader mVertexShader;
		PixelShader mPixelShader;

		RenderTarget mDepthMapRenderTarget;

		const Camera* mCamera = nullptr;
		float mMaxDepth = 50.0f;
	};
}
