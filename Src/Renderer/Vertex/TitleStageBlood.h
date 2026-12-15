#pragma once
#include <memory>
#include <DxLib.h>
#include "ModelMaterial.h"
#include "ModelRenderer.h"
#include "../../Manager/SceneManager.h"
#include "../../Camera/Camera.h"

/// @brief タイトル画面のステージ各所に飛び散った血痕・血飛沫を頂点シェーダ主導で描画するヘルパー
class TitleStageBlood
{
public:

	static constexpr float BLOOD_AMOUNT    = 1.00f;
	static constexpr float CLOT_BUMP       = 0.35f;
	static constexpr float SPLATTER_SCALE  = 1.00f;
	static constexpr float WET_GLOSS       = 0.85f;
	static constexpr float DROPLET_FREQ    = 1.00f;
	static constexpr float SPLATTER_CUTOFF = 0.525f;

	// 濡れた暗赤色の鮮血カラーと黒ずんだ凝血カラー
	static constexpr FLOAT4 FRESH_BLOOD_PARAM = { 0.44f, 0.012f, 0.018f, DROPLET_FREQ };
	static constexpr FLOAT4 DRIED_BLOOD_PARAM = { 0.11f, 0.004f, 0.007f, SPLATTER_CUTOFF };

	/// @brief タイトルステージ用の血飛沫シェーダを初期化する
	void Initialize(int stageModelId, const VECTOR& stagePos)
	{
		if (stageModelId == -1) { return; }

		stageModelId_ = stageModelId;

		material_ = std::make_unique<ModelMaterial>(
			"TitleStageVS.cso", 2,
			"TitleStagePS.cso", 3);
		material_->SetTextureAddress(ModelMaterial::TEXADDRESS::WRAP);

		// VS定数バッファ (b7)
		material_->AddConstBufVS({ stagePos.x, stagePos.y, stagePos.z, BLOOD_AMOUNT });
		material_->AddConstBufVS({ CLOT_BUMP, SPLATTER_SCALE, 0.0f, 0.0f });

		// PS定数バッファ (b4)
		const VECTOR cameraPos = SceneManager::GetInstance().GetCamera().GetPos();
		material_->AddConstBufPS({ cameraPos.x, cameraPos.y, cameraPos.z, WET_GLOSS });
		material_->AddConstBufPS(FRESH_BLOOD_PARAM);
		material_->AddConstBufPS(DRIED_BLOOD_PARAM);

		renderer_ = std::make_unique<ModelRenderer>(stageModelId_, *material_);
	}

	/// @brief 血飛沫シェーダを適用してタイトルステージを描画する
	void Draw(int stageModelId, const VECTOR& stagePos)
	{
		if (stageModelId == -1 || !material_ || !renderer_) { return; }

		stageModelId_ = stageModelId;

		const float time = SceneManager::GetInstance().GetTotalTime();
		const VECTOR cameraPos = SceneManager::GetInstance().GetCamera().GetPos();

		material_->SetConstBufVS(0, { stagePos.x, stagePos.y, stagePos.z, BLOOD_AMOUNT });
		material_->SetConstBufVS(1, { CLOT_BUMP, SPLATTER_SCALE, time, 0.0f });

		material_->SetConstBufPS(0, { cameraPos.x, cameraPos.y, cameraPos.z, WET_GLOSS });
		material_->SetConstBufPS(1, FRESH_BLOOD_PARAM);
		material_->SetConstBufPS(2, DRIED_BLOOD_PARAM);

		renderer_->Draw();
	}

private:

	int stageModelId_ = -1;
	std::unique_ptr<ModelMaterial> material_ = nullptr;
	std::unique_ptr<ModelRenderer> renderer_ = nullptr;
};
