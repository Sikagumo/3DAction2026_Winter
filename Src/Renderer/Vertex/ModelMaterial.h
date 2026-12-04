#pragma once
#include <string>
#include <vector>
#include <map>
#include <DxLib.h>

class ModelMaterial
{
public:

	struct Param
	{
		// 拡散光
		COLOR_F colorDiffuse;

		// 環境光の色
		COLOR_F colorAmbient;

		// 鏡面反射の色
		COLOR_F colorSpecular;

		// 光の方向
		VECTOR lightDir;

		// 鏡面反射の強さ(0.0～1.0)
		float specularPow;

		// 描画地点(カメラ)からの位置
		VECTOR viewPos;

		float dummy;
	};


	// 設定できる最大のテクスチャの数
	static constexpr int MAX_TEXTURES = 4;

	// テクスチャアドレスタイプ
	enum class TEXADDRESS
	{
		NONE = 0,
		WRAP,
		MIRROR,
		CLAMP,
		BORDER,
		MAX
	};

	/// @brief コンストラクタ
	/// @param shaderFileNameVS 頂点シェーダーファイル名
	/// @param constBufFloat4SizeVS 頂点定数バッファの確保サイズ(FLOAT4単位)
	/// @param shaderFileNamePS ピクセルシェーダーファイル名
	/// @param constBufFloat4SizePS ピクセル定数バッファの確保サイズ(FLOAT4単位)
	ModelMaterial(const std::string& shaderFileNameVS, int constBufFloat4SizeVS,
				  const std::string& shaderFileNamePS, int constBufFloat4SizePS);

	/// @brief デストラクタ
	~ModelMaterial(void);

	/// @brief 頂点シェーダ用定数バッファを追加
	void AddConstBufVS(const FLOAT4& constBuf);

	/// @brief ピクセルシェーダ用定数バッファを追加
	void AddConstBufPS(const FLOAT4& constBuf);

	/// @brief 頂点シェーダ用定数バッファを更新
	void SetConstBufVS(int index, const FLOAT4& constBuf);

	/// @brief ピクセルシェーダ用定数バッファを更新
	void SetConstBufPS(int index, const FLOAT4& constBuf);

	/// @brief テクスチャを更新
	/// @param slot テクスチャスロット番号
	/// @param texDiffuse テクスチャハンドル
	void SetTextureBuf(int slot, int texDiffuse);

	/// @brief 頂点シェーダハンドル取得
	int GetShaderVS(void) const { return shaderVS_; }

	/// @brief ピクセルシェーダハンドル取得
	int GetShaderPS(void) const { return shaderPS_; }

	/// @brief 頂点定数バッファハンドル取得
	int GetConstBufVS(void) const { return constBufVS_; }

	/// @brief ピクセル定数バッファハンドル取得
	int GetConstBufPS(void) const { return constBufPS_; }

	/// @brief 頂点定数バッファ配列取得
	const std::vector<FLOAT4>& GetConstBufsVS(void) const { return constBufsVS_; }

	/// @brief ピクセル定数バッファ配列取得
	const std::vector<FLOAT4>& GetConstBufsPS(void) const { return constBufsPS_; }

	/// @brief テクスチャマップ取得
	const std::map<int, int>& GetTextures(void) const { return textures_; }

	/// @brief テクスチャアドレス取得
	TEXADDRESS GetTextureAddress(void) const { return texAddress_; }

	/// @brief テクスチャアドレス設定
	void SetTextureAddress(TEXADDRESS texA) { texAddress_ = texA; }


private:

	// 頂点シェーダ
	int shaderVS_ = -1;

	// ピクセルシェーダ
	int shaderPS_ = -1;

	// 頂点定数バッファの確保サイズ(FLOAT4をいくつ作るか)
	int constBufFloat4SizeVS_ = 0;

	// 頂点定数バッファハンドル
	int constBufVS_ = -1;

	// ピクセル定数バッファの確保サイズ(FLOAT4をいくつ作るか)
	int constBufFloat4SizePS_ = 0;

	// ピクセル定数バッファハンドル
	int constBufPS_ = -1;

	// テクスチャアドレス
	TEXADDRESS texAddress_ = TEXADDRESS::CLAMP;

	// 頂点定数バッファ
	std::vector<FLOAT4> constBufsVS_;

	// ピクセル定数バッファ
	std::vector<FLOAT4> constBufsPS_;

	// 画像
	std::map<int, int> textures_;

};
