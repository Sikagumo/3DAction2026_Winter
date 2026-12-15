#pragma once
#include <memory>
#include <DxLib.h>
#include "../Application.h"
#include "../Manager/SceneManager.h"
#include "../Camera/Camera.h"
#include "PixelMaterial.h"
#include "PixelRenderer.h"

/// @brief タイトル画面全体に流動する赤黒い霧をかけるフルスクリーン・ポストエフェクト
class TitleFogEffect
{
public:

	static constexpr float FOG_DENSITY  = 0.92f;
	static constexpr float FLOW_SPEED   = 1.00f;
	static constexpr float REFRACT_AMP  = 0.0025f;
	static constexpr float VIGNETTE_STR = 0.56f;

	// より暗く重厚に沈めた赤黒い霧の暗赤色成分と漆黒成分
	static constexpr FLOAT4 CRIMSON_FOG_PARAM = { 0.24f, 0.006f, 0.012f, REFRACT_AMP };
	static constexpr FLOAT4 MIASMA_FOG_PARAM  = { 0.006f, 0.001f, 0.002f, VIGNETTE_STR };

	TitleFogEffect(void) = default;

	~TitleFogEffect(void)
	{
		if (postEffectScreen_ != -1)
		{
			DeleteGraph(postEffectScreen_);
			postEffectScreen_ = -1;
		}
	}

	/// @brief 赤黒い霧ポストエフェクト用シェーダとオフスクリーンを初期化する
	void Initialize(void)
	{
		if (postEffectScreen_ == -1)
		{
			postEffectScreen_ = MakeScreen(Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, true);
		}

		const int mainScreen = SceneManager::GetInstance().GetMainScreen();
		const float aspect = static_cast<float>(Application::SCREEN_SIZE_X) / static_cast<float>(Application::SCREEN_SIZE_Y);

		material_ = std::make_unique<PixelMaterial>("TitleFogPS.cso", 3);
		material_->SetTextureAddress(PixelMaterial::TEXADDRESS::CLAMP);
		material_->AddTextureBuf(mainScreen);

		material_->AddConstBuf({ 0.0f, FOG_DENSITY, FLOW_SPEED, aspect });
		material_->AddConstBuf(CRIMSON_FOG_PARAM);
		material_->AddConstBuf(MIASMA_FOG_PARAM);

		renderer_ = std::make_unique<PixelRenderer>(*material_);
		renderer_->MakeSquereVertex({ 0, 0 }, { Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y });
	}

	/// @brief 現在のメインスクリーン全体に動きのある赤黒い霧を合成する
	void Draw(void)
	{
		if (postEffectScreen_ == -1 || !material_ || !renderer_) { return; }

		const int mainScreen = SceneManager::GetInstance().GetMainScreen();
		const float time = SceneManager::GetInstance().GetTotalTime();
		const float aspect = static_cast<float>(Application::SCREEN_SIZE_X) / static_cast<float>(Application::SCREEN_SIZE_Y);

		material_->SetTextureBuf(0, mainScreen);
		material_->SetConstBuf(0, { time, FOG_DENSITY, FLOW_SPEED, aspect });
		material_->SetConstBuf(1, CRIMSON_FOG_PARAM);
		material_->SetConstBuf(2, MIASMA_FOG_PARAM);

		SetDrawScreen(postEffectScreen_);
		ClearDrawScreen();
		renderer_->Draw();

		SetDrawScreen(mainScreen);
		DrawGraph(0, 0, postEffectScreen_, false);

		// 2D合成後にZバッファをクリアし、SetDrawScreen切替でリセットされた3Dカメラを復元して手前の剣シェーダを正しく描画させる
		ClearDrawScreenZBuffer();
		SceneManager::GetInstance().GetCamera().SetBeforeDraw();
	}

private:

	int postEffectScreen_ = -1;
	std::unique_ptr<PixelMaterial> material_ = nullptr;
	std::unique_ptr<PixelRenderer> renderer_ = nullptr;
};
