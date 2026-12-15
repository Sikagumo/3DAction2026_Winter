#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <DxLib.h>
#include "../../Manager/ResourceManager.h"
#include "../../Manager/SceneManager.h"
#include "../../Camera/Camera.h"
#include "../../Utility/UtilityMath.h"

/// @brief 回避成功による無敵時間中にプレイヤーモデル(Player.mv1)の残像を頂点シェーダで描画するヘルパー
class PlayerAfterimage
{
public:

	static constexpr int   HISTORY_SIZE    = 16;
	static constexpr int   GHOST_COUNT     = 4;
	static constexpr int   FRAME_STEP      = 3;
	static constexpr float MIN_GHOST_STEP  = 11.0f;
	static constexpr float MAX_GHOST_DIST  = 140.0f;

	PlayerAfterimage(void) = default;

	~PlayerAfterimage(void)
	{
		Release();
	}

	/// @brief ボーン数別残像頂点シェーダ・ピクセルシェーダ・定数バッファを初期化する
	void Initialize(const VECTOR& initPos)
	{
		Release();

		shaderVS4_ = LoadVertexShader((ResourceManager::PATH_SHADER + "PlayerAfterimage4VS.cso").c_str());
		shaderVS8_ = LoadVertexShader((ResourceManager::PATH_SHADER + "PlayerAfterimage8VS.cso").c_str());
		shaderPS_  = LoadPixelShader((ResourceManager::PATH_SHADER + "PlayerAfterimagePS.cso").c_str());

		constBufVS_ = CreateShaderConstantBuffer(sizeof(FLOAT4) * 3);
		constBufPS_ = CreateShaderConstantBuffer(sizeof(FLOAT4) * 3);

		ResetHistory(initPos, VGet(0.0f, 0.0f, -1.0f));
		isActive_ = false;
	}

	/// @brief リソース解放
	void Release(void)
	{
		if (shaderVS4_ != -1)  { DeleteShader(shaderVS4_); shaderVS4_ = -1; }
		if (shaderVS8_ != -1)  { DeleteShader(shaderVS8_); shaderVS8_ = -1; }
		if (shaderPS_  != -1)  { DeleteShader(shaderPS_);  shaderPS_  = -1; }
		if (constBufVS_ != -1) { DeleteShaderConstantBuffer(constBufVS_); constBufVS_ = -1; }
		if (constBufPS_ != -1) { DeleteShaderConstantBuffer(constBufPS_); constBufPS_ = -1; }
	}

	/// @brief 新しい回避行動を開始した際に履歴基準と発火フラグをリセットする
	void OnStartDodge(const VECTOR& currentPos, const VECTOR& dodgeDir)
	{
		isActive_ = false;

		VECTOR backDir = VScale(dodgeDir, -1.0f);
		backDir.y = 0.0f;
		if (VSquareSize(backDir) > 1e-4f)
		{
			fallbackTrailDir_ = VNorm(backDir);
		}
		ResetHistory(currentPos, fallbackTrailDir_);
	}

	/// @brief 回避によって敵攻撃のダメージを受けなかった瞬間に呼び出し、残像を有効化する
	void Activate(float maxInvTime)
	{
		isActive_ = true;
		if (maxInvTime > 0.0f)
		{
			maxInvTime_ = maxInvTime;
		}
	}

	/// @brief 毎フレームのプレイヤー移動後座標を記録し、回避無敵終了時に自動無効化する
	void Update(const VECTOR& currentPos, const VECTOR& playerBackDir, float remainingInvTime, bool isDodgeStartup)
	{
		// 直近フレームからの移動ベクトルで残像の尾の向きを更新
		const VECTOR latestPrev = posHistory_[headIdx_];
		VECTOR moveDelta = VSub(latestPrev, currentPos);
		moveDelta.y = 0.0f;
		if (VSquareSize(moveDelta) > 0.25f)
		{
			fallbackTrailDir_ = VNorm(moveDelta);
		}
		else
		{
			VECTOR flatBack = { playerBackDir.x, 0.0f, playerBackDir.z };
			if (VSquareSize(flatBack) > 1e-4f)
			{
				fallbackTrailDir_ = VNorm(flatBack);
			}
		}

		// リングバッファへ現在座標を記録
		headIdx_ = (headIdx_ + 1) % HISTORY_SIZE;
		posHistory_[headIdx_] = currentPos;

		// 回避無敵時間が終了したら残像シェーダを無効化
		if (remainingInvTime <= 0.0f && !isDodgeStartup)
		{
			isActive_ = false;
		}
	}

	/// @brief 現在残像が有効かどうか
	bool IsActive(void) const { return isActive_; }

	/// @brief 回避無敵中の間のみ、ボーン追従残像頂点シェーダでプレイヤー残像を描画する
	void Draw(int playerModelId, const VECTOR& currentPos, float remainingInvTime)
	{
		if (!isActive_ || remainingInvTime <= 0.0f || playerModelId == -1) { return; }
		if (shaderVS4_ == -1 || shaderVS8_ == -1 || shaderPS_ == -1) { return; }
		if (constBufVS_ == -1 || constBufPS_ == -1) { return; }

		const float time = SceneManager::GetInstance().GetTotalTime();
		const VECTOR cameraPos = SceneManager::GetInstance().GetCamera().GetPos();

		const float safeMax = (std::max)(maxInvTime_, 0.1f);
		const float invFade = (std::min)(1.0f, (std::max)(0.20f, remainingInvTime / (safeMax * 0.32f)));

		const int texIdx = MV1GetMaterialDifMapTexture(playerModelId, 0);
		const int playerTex = (texIdx >= 0) ? MV1GetTextureGraphHandle(playerModelId, texIdx) : -1;

		SetUseZBuffer3D(TRUE);
		SetWriteZBuffer3D(FALSE);
		MV1SetUseOrigShader(TRUE);
		SetUsePixelShader(shaderPS_);
		if (playerTex != -1)
		{
			SetUseTextureToShader(0, playerTex);
		}

		// PS定数バッファ更新 (b4)
		{
			FLOAT4* psPtr = static_cast<FLOAT4*>(GetBufferShaderConstantBuffer(constBufPS_));
			if (psPtr != nullptr)
			{
				psPtr[0] = { cameraPos.x, cameraPos.y, cameraPos.z, 1.85f }; // g_camera_pos, g_rim_power
				psPtr[1] = { 0.25f, 0.78f, 1.00f, 0.35f };                  // g_core_color(蒼白幻影), g_tex_blend
				psPtr[2] = { 0.80f, 0.96f, 1.00f, 0.22f };                  // g_edge_color, g_scan_freq
			}
			UpdateShaderConstantBuffer(constBufPS_);
			SetShaderConstantBuffer(constBufPS_, DX_SHADERTYPE_PIXEL, 4);
		}

		const int tlNum = MV1GetTriangleListNum(playerModelId);

		// 古い残像(g=GHOST_COUNT)からプレイヤー本体の密着無敵リム(g=0)まで順番に描画
		for (int g = GHOST_COUNT; g >= 0; --g)
		{
			const float layerRate = (g == 0) ? 0.0f : (static_cast<float>(g) / static_cast<float>(GHOST_COUNT));

			VECTOR ghostOffset = { 0.0f, 0.0f, 0.0f };
			VECTOR trailDir    = fallbackTrailDir_;

			if (g > 0)
			{
				const int backFrames = (std::min)(HISTORY_SIZE - 1, g * FRAME_STEP);
				const int histIdx = (headIdx_ - backFrames + HISTORY_SIZE) % HISTORY_SIZE;
				ghostOffset = VSub(posHistory_[histIdx], currentPos);

				const float rawDist = VSize(ghostOffset);
				if (rawDist > 1.0f)
				{
					trailDir = VScale(ghostOffset, 1.0f / rawDist);
					const float clampedDist = (std::min)(MAX_GHOST_DIST, (std::max)(rawDist, MIN_GHOST_STEP * g));
					ghostOffset = VScale(trailDir, clampedDist);
				}
				else
				{
					// その場回避や壁際回避でも残像がはっきり視認できるよう最小ステップオフセットを保証
					ghostOffset = VScale(trailDir, MIN_GHOST_STEP * g);
				}
			}

			const float alpha   = (g == 0) ? 0.52f : (0.78f * (1.0f - layerRate * 0.65f));
			const float stretch = (g == 0) ? 3.2f  : (6.0f + 3.8f * layerRate);
			const float expand  = (g == 0) ? 0.50f : 0.18f;

			SetDrawBlendMode((g == 0) ? DX_BLENDMODE_ADD : DX_BLENDMODE_ALPHA, 255);

			FLOAT4* vsPtr = static_cast<FLOAT4*>(GetBufferShaderConstantBuffer(constBufVS_));
			if (vsPtr != nullptr)
			{
				vsPtr[0] = { ghostOffset.x, ghostOffset.y, ghostOffset.z, alpha };
				vsPtr[1] = { trailDir.x, trailDir.y, trailDir.z, stretch };
				vsPtr[2] = { expand, time, invFade, layerRate };
			}
			UpdateShaderConstantBuffer(constBufVS_);
			SetShaderConstantBuffer(constBufVS_, DX_SHADERTYPE_VERTEX, 7);

			// Player.mv1の4ボーンTL[0]と8ボーンTL[1]をそれぞれの頂点シェーダで正確にスキニング描画
			for (int tl = 0; tl < tlNum; ++tl)
			{
				const int vt = MV1GetTriangleListVertexType(playerModelId, tl);
				if (vt == DX_MV1_VERTEX_TYPE_NMAP_4FRAME)
				{
					SetUseVertexShader(shaderVS4_);
					MV1DrawTriangleList(playerModelId, tl);
				}
				else if (vt == DX_MV1_VERTEX_TYPE_NMAP_8FRAME)
				{
					SetUseVertexShader(shaderVS8_);
					MV1DrawTriangleList(playerModelId, tl);
				}
			}
		}

		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		SetUseTextureToShader(0, -1);
		SetUseVertexShader(-1);
		SetUsePixelShader(-1);
		MV1SetUseOrigShader(FALSE);
		SetWriteZBuffer3D(TRUE);
	}

private:

	void ResetHistory(const VECTOR& pos, const VECTOR& trailDir)
	{
		posHistory_.fill(pos);
		headIdx_ = 0;
		fallbackTrailDir_ = trailDir;
	}

	int shaderVS4_  = -1;
	int shaderVS8_  = -1;
	int shaderPS_   = -1;
	int constBufVS_ = -1;
	int constBufPS_ = -1;

	bool  isActive_   = false;
	float maxInvTime_ = 0.45f;

	std::array<VECTOR, HISTORY_SIZE> posHistory_{};
	int    headIdx_          = 0;
	VECTOR fallbackTrailDir_ = { 0.0f, 0.0f, -1.0f };
};
