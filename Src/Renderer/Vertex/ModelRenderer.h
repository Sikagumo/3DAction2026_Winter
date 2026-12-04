#pragma once
#include <DxLib.h>
#include <vector>
#include "./ModelMaterial.h"

class ModelRenderer
{
public:

	// 頂点シェーダ用オリジナル定数バッファの使用開始スロット
	static constexpr int CONSTANT_BUF_SLOT_BEGIN_VS = 7;

	// ピクセルシェーダ用オリジナル定数バッファの使用開始スロット
	static constexpr int CONSTANT_BUF_SLOT_BEGIN_PS = 4;

	/// @brief コンストラクタ
	/// @param modelId モデルハンドルID
	/// @param modelMaterial モデルマテリアル
	ModelRenderer(int& modelId, ModelMaterial& modelMaterial);

	/// @brief デストラクタ
	~ModelRenderer(void) = default;

	/// @brief シェーダを適用してモデルを描画
	void Draw(void);


private:

	// モデルのハンドルID
	int& modelId_;

	// モデルマテリアル
	ModelMaterial& modelMaterial_;

	/// @brief シェーダ設定(頂点)
	void SetReserveVS(void);

	/// @brief シェーダ設定(ピクセル)
	void SetReservePS(void);

	/// @brief 定数バッファを転送してシェーダへ割り当て
	void ApplyConstantBuffer(int constBufHandle, const std::vector<FLOAT4>& constBufs, int shaderType, int slot) const;

	/// @brief テクスチャをシェーダへ設定または解除
	void ApplyTextures(bool isBind) const;

};
