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

/// @brief タイトル画面の近接カメラ専用・高解像度な刀身＆呪いオーラ描画ヘルパー
class TitleSwordAura
{
public:

	/// @brief 高解像度呪いオーラのレイヤー別パラメータ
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

	// 近接アップ表示でも層間の段差や粗さが出ない5層の高密度オーラ構成(力強い炎量＆重厚な暗赤色)
	static constexpr std::array<LayerParam, 5> LAYERS = { {
		// 0: 最外層・峰と刃先の双方から大きく立ち昇る漆黒と暗血の外炎
		{
			.blendMode   = DX_BLENDMODE_ALPHA,
			.shellExpand = 0.0150f,
			.waveAmp     = 0.0125f,
			.waveFreq    = 28.0f,
			.waveSpeed   = 2.8f,
			.risePow     = 0.0040f,
			.tipBoost    = 0.42f,
			.twistAmp    = 0.0024f,
			.coreColor   = { 0.36f, 0.005f, 0.010f, 0.95f },
			.darkColor   = { 0.005f, 0.000f, 0.001f, 1.70f },
			.auraParam   = { 1.05f, 0.56f, 0.24f, 0.0f },
		},
		// 1: 外中層・濃密に渦巻く黒紅の怨念炎
		{
			.blendMode   = DX_BLENDMODE_ALPHA,
			.shellExpand = 0.0114f,
			.waveAmp     = 0.0098f,
			.waveFreq    = 34.0f,
			.waveSpeed   = 3.4f,
			.risePow     = 0.0032f,
			.tipBoost    = 0.38f,
			.twistAmp    = 0.0020f,
			.coreColor   = { 0.48f, 0.007f, 0.013f, 0.96f },
			.darkColor   = { 0.006f, 0.001f, 0.002f, 1.55f },
			.auraParam   = { 1.25f, 0.68f, 0.22f, 0.0f },
		},
		// 2: 中層・激しく逆立つ暗赤色の主呪炎(漆黒の煙縁と深い血色の炎芯)
		{
			.blendMode   = DX_BLENDMODE_ALPHA,
			.shellExpand = 0.0080f,
			.waveAmp     = 0.0074f,
			.waveFreq    = 40.0f,
			.waveSpeed   = 4.1f,
			.risePow     = 0.0024f,
			.tipBoost    = 0.34f,
			.twistAmp    = 0.0015f,
			.coreColor   = { 0.58f, 0.009f, 0.016f, 0.96f },
			.darkColor   = { 0.007f, 0.001f, 0.002f, 1.40f },
			.auraParam   = { 1.48f, 0.82f, 0.20f, 1.0f },
		},
		// 3: 内中層・濃く脈打つ深紅黒の呪炎フィラメント
		{
			.blendMode   = DX_BLENDMODE_ALPHA,
			.shellExpand = 0.0048f,
			.waveAmp     = 0.0052f,
			.waveFreq    = 48.0f,
			.waveSpeed   = 4.8f,
			.risePow     = 0.0016f,
			.tipBoost    = 0.30f,
			.twistAmp    = 0.0011f,
			.coreColor   = { 0.66f, 0.011f, 0.019f, 0.96f },
			.darkColor   = { 0.008f, 0.001f, 0.003f, 1.30f },
			.auraParam   = { 1.75f, 0.96f, 0.18f, 1.0f },
		},
		// 4: 最内層・刀身際で深く燃え盛る暗血色の炎核(白飛びしない重厚な暗赤加算)
		{
			.blendMode   = DX_BLENDMODE_ADD,
			.shellExpand = 0.0022f,
			.waveAmp     = 0.0032f,
			.waveFreq    = 58.0f,
			.waveSpeed   = 5.6f,
			.risePow     = 0.0010f,
			.tipBoost    = 0.25f,
			.twistAmp    = 0.0007f,
			.coreColor   = { 0.44f, 0.008f, 0.014f, 0.76f },
			.darkColor   = { 0.000f, 0.000f, 0.000f, 1.20f },
			.auraParam   = { 2.08f, 1.12f, 0.18f, 2.0f },
		},
	} };

	// 近接表示用の刀身マルチスケールディテール倍率
	static constexpr float DETAIL_SCALE = 4.5f;

	/// @brief タイトル専用の高解像度刀身・呪いオーラ用シェーダを初期化する
	void Initialize(int swordModelId)
	{
		if (swordModelId == -1) { return; }

		swordModelId_ = swordModelId;

		const VECTOR cameraPos = SceneManager::GetInstance().GetCamera().GetPos();
		VECTOR lightDir = GetLightDirection();
		if (VSquareSize(lightDir) < 0.0001f)
		{
			lightDir = VGet(0.3f, -0.6f, 0.7f);
		}

		// 1. 高解像度な刀身本体シェーダ(ディテール法線＋鍛造微細グレイン＋PBR風スペキュラ)
		swordMaterial_ = std::make_unique<ModelMaterial>(
			"TitleSwordVS.cso", 0,
			"TitleSwordPS.cso", 2);
		swordMaterial_->SetTextureAddress(ModelMaterial::TEXADDRESS::WRAP);
		swordMaterial_->AddConstBufPS({ cameraPos.x, cameraPos.y, cameraPos.z, 0.0f });
		swordMaterial_->AddConstBufPS({ lightDir.x, lightDir.y, lightDir.z, DETAIL_SCALE });
		swordRenderer_ = std::make_unique<ModelRenderer>(swordModelId_, *swordMaterial_);

		// 2. 高解像度な3Dプロシージャル呪いオーラシェーダ
		auraMaterial_ = std::make_unique<ModelMaterial>(
			"TitleSwordAuraVS.cso", 2,
			"TitleSwordAuraPS.cso", 4);
		auraMaterial_->SetTextureAddress(ModelMaterial::TEXADDRESS::WRAP);

		const auto& layer0 = LAYERS[0];
		auraMaterial_->AddConstBufVS({ 0.0f, layer0.shellExpand, layer0.waveAmp, layer0.waveFreq });
		auraMaterial_->AddConstBufVS({ layer0.waveSpeed, layer0.risePow, layer0.tipBoost, layer0.twistAmp });

		auraMaterial_->AddConstBufPS({ cameraPos.x, cameraPos.y, cameraPos.z, 0.0f });
		auraMaterial_->AddConstBufPS(layer0.coreColor);
		auraMaterial_->AddConstBufPS(layer0.darkColor);
		auraMaterial_->AddConstBufPS(layer0.auraParam);

		auto& res = ResourceManager::GetInstance();
		auraMaterial_->SetTextureBuf(4, res.LoadHandleId(ResourceManager::SRC::IMAGE_AURA_VEIN));

		auraRenderer_ = std::make_unique<ModelRenderer>(swordModelId_, *auraMaterial_);
	}

	/// @brief 高解像度ディテール法線シェーダを用いて刀身本体を描画する
	void DrawSwordModel(int swordModelId)
	{
		if (swordModelId == -1 || !swordMaterial_ || !swordRenderer_) { return; }

		swordModelId_ = swordModelId;

		const float time = SceneManager::GetInstance().GetTotalTime();
		const VECTOR cameraPos = SceneManager::GetInstance().GetCamera().GetPos();
		VECTOR lightDir = GetLightDirection();
		if (VSquareSize(lightDir) < 0.0001f)
		{
			lightDir = VGet(0.3f, -0.6f, 0.7f);
		}

		swordMaterial_->SetConstBufPS(0, { cameraPos.x, cameraPos.y, cameraPos.z, time });
		swordMaterial_->SetConstBufPS(1, { lightDir.x, lightDir.y, lightDir.z, DETAIL_SCALE });

		swordRenderer_->Draw();
	}

	/// @brief 5レイヤーの高精細3Dプロシージャル呪いオーラを描画する
	void DrawAura(int swordModelId)
	{
		if (swordModelId == -1 || !auraMaterial_ || !auraRenderer_) { return; }

		swordModelId_ = swordModelId;

		const float time = SceneManager::GetInstance().GetTotalTime();
		const VECTOR cameraPos = SceneManager::GetInstance().GetCamera().GetPos();

		SetUseZBuffer3D(TRUE);
		SetWriteZBuffer3D(FALSE);
		SetUseBackCulling(FALSE);

		for (const auto& layer : LAYERS)
		{
			SetDrawBlendMode(layer.blendMode, 255);

			auraMaterial_->SetConstBufVS(0, { time, layer.shellExpand, layer.waveAmp, layer.waveFreq });
			auraMaterial_->SetConstBufVS(1, { layer.waveSpeed, layer.risePow, layer.tipBoost, layer.twistAmp });

			auraMaterial_->SetConstBufPS(0, { cameraPos.x, cameraPos.y, cameraPos.z, time });
			auraMaterial_->SetConstBufPS(1, layer.coreColor);
			auraMaterial_->SetConstBufPS(2, layer.darkColor);
			auraMaterial_->SetConstBufPS(3, layer.auraParam);

			auraRenderer_->Draw();
		}

		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		SetUseBackCulling(TRUE);
		SetWriteZBuffer3D(TRUE);
	}

private:

	int swordModelId_ = -1;
	std::unique_ptr<ModelMaterial> swordMaterial_ = nullptr;
	std::unique_ptr<ModelRenderer> swordRenderer_ = nullptr;
	std::unique_ptr<ModelMaterial> auraMaterial_ = nullptr;
	std::unique_ptr<ModelRenderer> auraRenderer_ = nullptr;
};
