#include "Precompiled.h"
#include "ImpactFrameEffect.h"

#include "RenderObject.h"
#include "Texture.h"
#include "VertexTypes.h"
#include "GraphicsSystem.h"

using namespace BongoEngine;
using namespace BongoEngine::Graphics;

namespace
{
	const char* gLineStyleNames[] =
	{
		"Radial",
		"Speed",
		"Aura",
		"Contours"
	};

	// shadow, mid, paper, accent (colors picked from the reference images)
	struct PalettePreset
	{
		const char* name;
		Color shadow;
		Color mid;
		Color paper;
		Color accent;
	};

	const PalettePreset gPalettePresets[] =
	{
		{ "Manga (black and white)",	{ 0.00f, 0.00f, 0.00f, 1.0f }, { 0.50f, 0.50f, 0.50f, 1.0f }, { 1.00f, 1.00f, 1.00f, 1.0f }, { 1.00f, 0.10f, 0.10f, 1.0f } },
		{ "Red Skull",					{ 0.05f, 0.02f, 0.02f, 1.0f }, { 0.65f, 0.05f, 0.05f, 1.0f }, { 0.95f, 0.92f, 0.88f, 1.0f }, { 1.00f, 0.25f, 0.10f, 1.0f } },
		{ "Yellow Shock",				{ 0.02f, 0.02f, 0.00f, 1.0f }, { 1.00f, 0.55f, 0.05f, 1.0f }, { 1.00f, 0.93f, 0.20f, 1.0f }, { 1.00f, 0.30f, 0.10f, 1.0f } },
		{ "Sepia Ink",					{ 0.10f, 0.05f, 0.03f, 1.0f }, { 0.60f, 0.40f, 0.30f, 1.0f }, { 0.96f, 0.90f, 0.75f, 1.0f }, { 1.00f, 0.40f, 0.80f, 1.0f } },
		{ "Mint Ghost",					{ 0.02f, 0.04f, 0.04f, 1.0f }, { 0.45f, 0.65f, 0.60f, 1.0f }, { 0.85f, 0.95f, 0.90f, 1.0f }, { 1.00f, 0.10f, 0.15f, 1.0f } },
		{ "Neon Demon",					{ 0.02f, 0.00f, 0.00f, 1.0f }, { 0.85f, 0.05f, 0.05f, 1.0f }, { 1.00f, 0.90f, 0.75f, 1.0f }, { 0.20f, 1.00f, 0.30f, 1.0f } },
		{ "Blue Lightning",				{ 0.02f, 0.02f, 0.10f, 1.0f }, { 0.20f, 0.30f, 0.90f, 1.0f }, { 0.95f, 0.95f, 1.00f, 1.0f }, { 1.00f, 0.20f, 0.40f, 1.0f } }
	};

	const char* gPalettePresetNames[] =
	{
		gPalettePresets[0].name,
		gPalettePresets[1].name,
		gPalettePresets[2].name,
		gPalettePresets[3].name,
		gPalettePresets[4].name,
		gPalettePresets[5].name,
		gPalettePresets[6].name
	};

	float ToFloat(bool value)
	{
		return value ? 1.0f : 0.0f;
	}
}

void ImpactFrameEffect::Initialize(const std::filesystem::path& filePath)
{
	mVertexShader.Initialize<VertexPX>(filePath);
	mPixelShader.Initialize(filePath);
	mSampler.Initialize(Sampler::Filter::Linear, Sampler::AddressMode::Clamp);
	mImpactFrameBuffer.Initialize();
}

void ImpactFrameEffect::Terminate()
{
	mImpactFrameBuffer.Terminate();
	mSampler.Terminate();
	mPixelShader.Terminate();
	mVertexShader.Terminate();
}

void ImpactFrameEffect::Begin()
{
	mVertexShader.Bind();
	mPixelShader.Bind();
	mSampler.BindPS(0);

	for (uint32_t i = 0; i < mTextures.size(); ++i)
	{
		if (mTextures[i] != nullptr)
		{
			mTextures[i]->BindPS(i);
		}
	}

	GraphicsSystem* gs = GraphicsSystem::Get();
	const float screenWidth = static_cast<float>(gs->GetBackBufferWidth());
	const float screenHeight = static_cast<float>(gs->GetBackBufferHeight());

	// every pass gets the same data, the shader only reads what its mode needs
	ImpactFrameData data;
	data.mode = static_cast<int>(mMode);
	data.time = mTime;
	data.aspect = screenWidth / screenHeight;
	data.lineStyle = static_cast<int>(mLineStyle);

	data.hitPointX = mHitPoint[0];
	data.hitPointY = mHitPoint[1];
	data.lineCount = mLineCount;
	data.lineStrength = mLineStrength;

	data.splashSize = mSplashSize;
	data.blobAmount = mBlobAmount;
	data.outlineSize = mOutlineSize;
	data.shake = mShake;

	data.flash = mFlash;
	data.invert = ToFloat(mInvert);
	data.texelSizeX = 1.0f / screenWidth;
	data.texelSizeY = 1.0f / screenHeight;

	data.thresholdDark = mThresholdDark;
	data.thresholdLight = mThresholdLight;
	data.edgeThreshold = mEdgeThreshold;
	data.lineAngle = mLineAngle;

	data.auraSize = mAuraSize;
	data.ringCount = mRingCount;
	data.usePosterize = ToFloat(mUsePosterize);
	data.useEdgeLines = ToFloat(mUseEdgeLines);

	data.useLines = ToFloat(mUseLines);
	data.useSplash = ToFloat(mUseSplash);
	data.useBlobs = ToFloat(mUseBlobs);
	data.useOutline = ToFloat(mUseOutline);

	data.useAccentLines = ToFloat(mUseAccentLines);
	data.usePalette = ToFloat(mUsePalette);

	data.shadowColor = mShadowColor;
	data.midColor = mMidColor;
	data.paperColor = mPaperColor;
	data.accentColor = mAccentColor;

	mImpactFrameBuffer.Update(data);
	mImpactFrameBuffer.BindPS(0);
}

void ImpactFrameEffect::End()
{
	for (uint32_t i = 0; i < mTextures.size(); ++i)
	{
		Texture::UnbindPS(i);
	}
}

void ImpactFrameEffect::Render(const RenderObject& renderObject)
{
	renderObject.meshBuffer.Render();
}

void ImpactFrameEffect::SetTexture(const Texture* texture, uint32_t slot)
{
	ASSERT(slot < mTextures.size(), "ImpactFrameEffect: Invalid slot Index");
	mTextures[slot] = texture;
}

void ImpactFrameEffect::SetMode(Mode mode)
{
	mMode = mode;
}

void ImpactFrameEffect::SetTime(float time)
{
	mTime = time;
}

void ImpactFrameEffect::SetFlash(float flash)
{
	mFlash = flash;
}

void ImpactFrameEffect::SetInvert(bool invert)
{
	mInvert = invert;
}

void ImpactFrameEffect::ApplyPalettePreset(int preset)
{
	const PalettePreset& p = gPalettePresets[preset];
	mShadowColor = p.shadow;
	mMidColor = p.mid;
	mPaperColor = p.paper;
	mAccentColor = p.accent;
}

void ImpactFrameEffect::DebugUI()
{
	if (ImGui::CollapsingHeader("Colors", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Checkbox("Use Palette", &mUsePalette);
		if (ImGui::Combo("Preset", &mPalettePreset, gPalettePresetNames, static_cast<int>(std::size(gPalettePresetNames))))
		{
			ApplyPalettePreset(mPalettePreset);
		}
		ImGui::ColorEdit3("Shadow", &mShadowColor.r);
		ImGui::ColorEdit3("Mid", &mMidColor.r);
		ImGui::ColorEdit3("Paper", &mPaperColor.r);
		ImGui::ColorEdit3("Accent", &mAccentColor.r);
	}
	if (ImGui::CollapsingHeader("Ink (pass 1)", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Checkbox("Flat Tones", &mUsePosterize);
		ImGui::DragFloat("Shadow Threshold", &mThresholdDark, 0.01f, 0.0f, 1.0f);
		ImGui::DragFloat("Paper Threshold", &mThresholdLight, 0.01f, 0.0f, 1.0f);
		ImGui::Checkbox("Edge Lines", &mUseEdgeLines);
		ImGui::DragFloat("Edge Threshold", &mEdgeThreshold, 0.01f, 0.01f, 1.0f);
	}
	if (ImGui::CollapsingHeader("Burst (pass 2)", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Checkbox("Lines", &mUseLines);
		int lineStyle = static_cast<int>(mLineStyle);
		if (ImGui::Combo("Line Style", &lineStyle, gLineStyleNames, static_cast<int>(std::size(gLineStyleNames))))
		{
			mLineStyle = static_cast<LineStyle>(lineStyle);
		}
		ImGui::DragFloat2("Hit Point", mHitPoint, 0.01f, 0.0f, 1.0f);
		if (mLineStyle == LineStyle::Radial || mLineStyle == LineStyle::Speed)
		{
			ImGui::DragFloat("Line Count", &mLineCount, 1.0f, 10.0f, 600.0f);
			ImGui::DragFloat("Line Strength", &mLineStrength, 0.01f, 0.0f, 1.0f);
		}
		if (mLineStyle == LineStyle::Speed)
		{
			ImGui::SliderAngle("Line Angle", &mLineAngle);
		}
		if (mLineStyle == LineStyle::Aura || mLineStyle == LineStyle::Contours)
		{
			ImGui::DragFloat("Aura Size", &mAuraSize, 0.01f, 0.01f, 0.5f);
		}
		if (mLineStyle == LineStyle::Contours)
		{
			ImGui::DragFloat("Ring Count", &mRingCount, 0.1f, 1.0f, 20.0f);
		}
		ImGui::Checkbox("Splash", &mUseSplash);
		ImGui::DragFloat("Splash Size", &mSplashSize, 0.01f, 0.0f, 1.0f);
		ImGui::Checkbox("Blobs", &mUseBlobs);
		ImGui::DragFloat("Blob Amount", &mBlobAmount, 0.01f, 0.0f, 1.0f);
	}
	if (ImGui::CollapsingHeader("Composite (pass 3)", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Checkbox("Accent Lines", &mUseAccentLines);
		ImGui::Checkbox("Outline", &mUseOutline);
		ImGui::DragFloat("Outline Size", &mOutlineSize, 0.1f, 0.0f, 20.0f);
		ImGui::DragFloat("Shake", &mShake, 0.001f, 0.0f, 0.05f);
	}
}
