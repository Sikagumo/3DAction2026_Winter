#include "../Manager/ResourceManager.h"
#include <cassert>
#include <string>
#include "PixelMaterial.h"

PixelMaterial::PixelMaterial(const std::string& shaderFileName, int constBufFloat4Size)
	: constBufFloat4Size_(constBufFloat4Size)
	, texAddress_(TEXADDRESS::CLAMP)
{
	// ピクセルシェーダのロード
	shader_ = LoadPixelShader(
		(ResourceManager::PATH_SHADER + shaderFileName).c_str());

	// ピクセルシェーダー用の定数バッファを作成
	if (constBufFloat4Size_ > 0)
	{
		assert(shader_ != -1);
		constBuf_ = CreateShaderConstantBuffer(sizeof(FLOAT4) * constBufFloat4Size_);
	}
}

PixelMaterial::~PixelMaterial(void)
{
	if (shader_ != -1)
	{
		DeleteShader(shader_);
	}
	if (constBuf_ != -1)
	{
		DeleteShaderConstantBuffer(constBuf_);
	}
}

void PixelMaterial::AddConstBuf(const FLOAT4& constBuf)
{
	if (constBufFloat4Size_ > static_cast<int>(constBufs_.size()))
	{
		constBufs_.emplace_back(constBuf);
	}
}

void PixelMaterial::SetConstBuf(int idx, const FLOAT4& constBuf)
{
	if (idx < 0 || idx >= static_cast<int>(constBufs_.size()))
	{
#ifdef _DEBUG
		OutputDebugString("\n指定された定数バッファのインデックスは範囲外です。\n");
#endif
		return;
	}

	constBufs_[idx] = constBuf;
}

void PixelMaterial::AddTextureBuf(int texDiffuse)
{
	if (MAX_TEXTURES > static_cast<int>(textures_.size()))
	{
		textures_.emplace_back(texDiffuse);
	}
}

void PixelMaterial::SetTextureBuf(int idx, int texDiffuse)
{
	if (idx < 0 || idx >= static_cast<int>(textures_.size()))
	{
#ifdef _DEBUG
		OutputDebugString("\n指定されたテクスチャのインデックスは範囲外です。\n");
#endif
		return;
	}

	textures_[idx] = texDiffuse;
}
