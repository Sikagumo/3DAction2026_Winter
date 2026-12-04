#pragma once
#include <DxLib.h>
#include "../Common/Vector2.h"
#include "../Renderer/PixelMaterial.h"

class PixelRenderer
{

public:

	// ピクセルシェーダ用オリジナル定数バッファの使用開始スロット
	static constexpr int CONSTANT_BUF_SLOT_BEGIN_PS = 4;

	// 頂点数
	static constexpr int NUM_VERTEX = 4;

	// 頂点インデックス数
	static constexpr int NUM_VERTEX_IDX = 6;

	// ポリゴン数
	static constexpr int NUM_POLYGON = 2;

	/// @brief コンストラクタ
	/// @param pixelMaterial ピクセルマテリアル
	PixelRenderer(PixelMaterial& pixelMaterial);

	/// @brief デストラクタ
	~PixelRenderer(void) = default;

	/// @brief 描画矩形の頂点生成
	/// @param pos 描画開始位置
	/// @param size 描画サイズ
	void MakeSquereVertex(Vector2 pos, Vector2 size);

	/// @brief 現在の座標・サイズで描画矩形の頂点生成
	void MakeSquereVertex(void);

	/// @brief 座標設定
	void SetPos(const Vector2& pos) { pos_ = pos; }

	/// @brief 画像サイズ設定
	void SetSize(const Vector2& size) { size_ = size; }

	/// @brief 描画
	void Draw(void);

	/// @brief 座標を指定して描画
	void Draw(int x, int y);

private:

	// 座標
	Vector2 pos_;

	// 描画サイズ
	Vector2 size_;

	// 頂点
	VERTEX2DSHADER vertexs_[NUM_VERTEX]{};

	// 頂点インデックス
	WORD indexes_[NUM_VERTEX_IDX]{};

	// ピクセルマテリアル
	PixelMaterial& pixelMaterial_;

};
