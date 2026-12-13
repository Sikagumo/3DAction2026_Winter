#pragma once
#include <array>
#include <cmath>
#include <memory>
#include <DxLib.h>
#include "ModelMaterial.h"
#include "ModelRenderer.h"
#include "../../Manager/ResourceManager.h"
#include "../../Manager/SceneManager.h"
#include "../../Camera/Camera.h"

/// @brief 刀の呪いオーラ描画を管理する共通ヘルパー
class SwordAura
{
public:

	/// @brief 呪いオーラのレイヤー別パラメータ
	struct LayerParam
	{
		int blendMode;
		float shellExpand;
		float waveAmp;
		float waveFreq;
		float waveSpeed;
		float risePow;
		float tipBoost;
		float twistAmp;
		FLOAT4 coreColor;
		FLOAT4 darkColor;
		FLOAT4 auraParam;
	};

	static constexpr std::array<LayerParam, 3> LAYERS = { {
		// 0: 外層・漆黒の瘴気(背景を暗く浸食し千切れ飛ぶ黒い怨念)
		{
			.blendMode   = DX_BLENDMODE_ALPHA,
			.shellExpand = 0.0105f,
			.waveAmp     = 0.0185f,
			.waveFreq    = 28.0f,
			.waveSpeed   = 2.8f,
			.risePow     = 0.0220f,
			.tipBoost    = 0.70f,
			.twistAmp    = 0.0065f,
			.coreColor   = { 0.50f, 0.015f, 0.025f, 0.86f },
			.darkColor   = { 0.012f, 0.001f, 0.004f, 1.80f },
			.auraParam   = { 4.8f, 0.50f, 0.24f, 0.0f },
		},
		// 1: 中層・赤黒い呪いの炎(漆黒の谷と深紅の尾根が激しく蠢く主オーラ)
		{
			.blendMode   = DX_BLENDMODE_ALPHA,
			.shellExpand = 0.0055f,
			.waveAmp     = 0.0135f,
			.waveFreq    = 36.0f,
			.waveSpeed   = 3.8f,
			.risePow     = 0.0140f,
			.tipBoost    = 0.60f,
			.twistAmp    = 0.0045f,
			.coreColor   = { 0.96f, 0.030f, 0.050f, 0.90f },
			.darkColor   = { 0.018f, 0.002f, 0.006f, 1.45f },
			.auraParam   = { 6.2f, 0.75f, 0.26f, 1.0f },
		},
		// 2: 内層・灼熱する呪血の核(刀身際で赤く迸る呪紋の閃光)
		{
			.blendMode   = DX_BLENDMODE_ADD,
			.shellExpand = 0.0022f,
			.waveAmp     = 0.0080f,
			.waveFreq    = 46.0f,
			.waveSpeed   = 5.0f,
			.risePow     = 0.0075f,
			.tipBoost    = 0.50f,
			.twistAmp    = 0.0025f,
			.coreColor   = { 1.00f, 0.075f, 0.055f, 0.95f },
			.darkColor   = { 0.00f, 0.000f, 0.000f, 1.25f },
			.auraParam   = { 7.8f, 1.05f, 0.28f, 2.0f },
		},
	} };

	/// @brief 呪いオーラ用シェーダマテリアルとレンダラを初期化する
	void Initialize(int swordModelId)
	{
		if (swordModelId == -1) { return; }

		swordModelId_ = swordModelId;

		material_ = std::make_unique<ModelMaterial>(
			"SwordAuraVS.cso", 2,
			"SwordAuraPS.cso", 4);
		material_->SetTextureAddress(ModelMaterial::TEXADDRESS::WRAP);

		const auto& layer0 = LAYERS[0];
		material_->AddConstBufVS({ 0.0f, layer0.shellExpand, layer0.waveAmp, layer0.waveFreq });
		material_->AddConstBufVS({ layer0.waveSpeed, layer0.risePow, layer0.tipBoost, layer0.twistAmp });

		const VECTOR cameraPos = SceneManager::GetInstance().GetCamera().GetPos();
		material_->AddConstBufPS({ cameraPos.x, cameraPos.y, cameraPos.z, 0.0f });
		material_->AddConstBufPS(layer0.coreColor);
		material_->AddConstBufPS(layer0.darkColor);
		material_->AddConstBufPS(layer0.auraParam);

		auto& res = ResourceManager::GetInstance();
		material_->SetTextureBuf(3, res.LoadHandleId(ResourceManager::SRC::IMAGE_AURA_NOISE));
		material_->SetTextureBuf(4, res.LoadHandleId(ResourceManager::SRC::IMAGE_AURA_VEIN));

		renderer_ = std::make_unique<ModelRenderer>(swordModelId_, *material_);
	}

	/// @brief 刀身本体を呪いの脈動に合わせて描画する
	static void DrawSwordModel(int swordModelId)
	{
		if (swordModelId == -1) { return; }

		const float t = SceneManager::GetInstance().GetTotalTime();
		const float pulse = (0.5f + 0.5f * std::sinf(t * 3.7f));
		MV1SetDifColorScale(swordModelId, COLOR_F(0.85f, 0.45f, 0.48f, 1.0f));
		MV1SetEmiColorScale(swordModelId, COLOR_F(0.22f + 0.16f * pulse, 0.01f, 0.02f, 1.0f));
		MV1DrawModel(swordModelId);
	}

	/// @brief 3レイヤーの呪いオーラを描画する
	void DrawAura(int swordModelId)
	{
		if (swordModelId == -1 || !material_ || !renderer_) { return; }

		swordModelId_ = swordModelId;

		const float time = SceneManager::GetInstance().GetTotalTime();
		const VECTOR cameraPos = SceneManager::GetInstance().GetCamera().GetPos();

		SetUseZBuffer3D(TRUE);
		SetWriteZBuffer3D(FALSE);
		SetUseBackCulling(FALSE);

		for (const auto& layer : LAYERS)
		{
			SetDrawBlendMode(layer.blendMode, 255);

			material_->SetConstBufVS(0, { time, layer.shellExpand, layer.waveAmp, layer.waveFreq });
			material_->SetConstBufVS(1, { layer.waveSpeed, layer.risePow, layer.tipBoost, layer.twistAmp });

			material_->SetConstBufPS(0, { cameraPos.x, cameraPos.y, cameraPos.z, time });
			material_->SetConstBufPS(1, layer.coreColor);
			material_->SetConstBufPS(2, layer.darkColor);
			material_->SetConstBufPS(3, layer.auraParam);

			renderer_->Draw();
		}

		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		SetUseBackCulling(TRUE);
		SetWriteZBuffer3D(TRUE);
	}

private:

	int swordModelId_ = -1;
	std::unique_ptr<ModelMaterial> material_ = nullptr;
	std::unique_ptr<ModelRenderer> renderer_ = nullptr;
};
