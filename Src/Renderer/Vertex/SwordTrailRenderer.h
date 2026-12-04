#pragma once
#include <DxLib.h>
#include <array>
#include <vector>

/// @brief 頂点シェーダで刀の軌道(剣閃)を生成・描画するクラス
class SwordTrailRenderer
{
public:

	// 頂点シェーダへ転送する履歴ノード数(SwordTrailVS.hlslのTRAIL_NODE_MAXと一致)
	static constexpr int TRAIL_NODE_MAX = 8;

	// スプライン補間用のメッシュ分割数(多いほど円弧が滑らかになる)
	static constexpr int MESH_DIV_NUM = 24;

	// 頂点シェーダ定数バッファの開始スロット
	static constexpr int CONSTANT_BUF_SLOT_VS = 7;

	// 定数バッファサイズ(FLOAT4単位: root[8] + tip[8] + color[1] + param[1] = 18)
	static constexpr int CONST_BUF_FLOAT4_SIZE = TRAIL_NODE_MAX * 2 + 2;

	SwordTrailRenderer(const COLOR_F& color = { 0.95f, 0.12f, 0.16f, 0.90f }, float taperRate = 0.55f);
	~SwordTrailRenderer(void);

	/// @brief 初期化(シェーダ読み込み・静的UVグリッド生成)
	void Initialize(void);

	/// @brief 履歴を現在位置でリセットする(抜刀開始時など)
	void Reset(const VECTOR& rootPos, const VECTOR& tipPos);

	/// @brief 刀の根元・切っ先座標の履歴を更新する
	/// @param rootPos 現在の鍔(根元)ワールド座標
	/// @param tipPos 現在の切っ先ワールド座標
	/// @param isSlashing 斬撃中か否か
	/// @param deltaTime 経過時間
	void Update(const VECTOR& rootPos, const VECTOR& tipPos, bool isSlashing, float deltaTime);

	/// @brief 頂点シェーダを用いて軌道を描画する
	void Draw(void);

private:

	int shaderVS_ = -1;
	int shaderPS_ = -1;
	int constBufVS_ = -1;

	COLOR_F color_;
	float taperRate_ = 0.55f;
	float alpha_ = 0.0f;
	bool isInitializedPos_ = false;

	std::array<FLOAT4, TRAIL_NODE_MAX> rootHistory_{};
	std::array<FLOAT4, TRAIL_NODE_MAX> tipHistory_{};

	std::vector<VERTEX3DSHADER> vertices_;
	std::vector<unsigned short> indices_;

	void BuildStaticGrid(void);
};
