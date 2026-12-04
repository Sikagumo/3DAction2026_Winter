#pragma once
#include <string>
#include <vector>
#include <DxLib.h>

class PixelMaterial
{

public:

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
	/// @param shaderFileName シェーダーファイル名
	/// @param constBufFloat4Size 定数バッファの確保サイズ(FLOAT4をいくつ作るか)
	PixelMaterial(const std::string& shaderFileName, int constBufFloat4Size);

	/// @brief デストラクタ
	~PixelMaterial(void);

	/// @brief 定数バッファを追加
	/// @param constBuf 追加する定数データ
	void AddConstBuf(const FLOAT4& constBuf);

	/// @brief 定数バッファを更新
	/// @param idx 更新するインデックス
	/// @param constBuf 更新する定数データ
	void SetConstBuf(int idx, const FLOAT4& constBuf);

	/// @brief テクスチャバッファを追加
	/// @param texDiffuse 追加するテクスチャハンドル
	void AddTextureBuf(int texDiffuse);

	/// @brief テクスチャを更新
	/// @param idx 更新するインデックス
	/// @param texDiffuse 更新するテクスチャハンドル
	void SetTextureBuf(int idx, int texDiffuse);

	/// @brief シェーダハンドル取得
	int GetShader(void) const { return shader_; }

	/// @brief 定数バッファハンドル取得
	int GetConstBuf(void) const { return constBuf_; }

	/// @brief 定数バッファ配列取得
	const std::vector<FLOAT4>& GetConstBufs(void) const { return constBufs_; }

	/// @brief テクスチャ配列取得
	const std::vector<int>& GetTextures(void) const { return textures_; }

	/// @brief テクスチャアドレス取得
	TEXADDRESS GetTextureAddress(void) const { return texAddress_; }

	/// @brief テクスチャアドレス設定
	void SetTextureAddress(TEXADDRESS texA) { texAddress_ = texA; }


private:

	// シェーダハンドル
	int shader_ = -1;

	// 定数バッファの確保サイズ(FLOAT4をいくつ作るか)
	int constBufFloat4Size_ = 0;

	// 定数バッファハンドル
	int constBuf_ = -1;

	// テクスチャアドレス
	TEXADDRESS texAddress_ = TEXADDRESS::CLAMP;

	// 定数バッファ
	std::vector<FLOAT4> constBufs_;

	// 画像
	std::vector<int> textures_;

};
