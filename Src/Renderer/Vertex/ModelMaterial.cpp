#include "../../Manager/ResourceManager.h"
#include "ModelMaterial.h"
#include <cassert>

ModelMaterial::ModelMaterial(const std::string& shaderFileNameVS, int constBufFloat4SizeVS
	, const std::string& shaderFileNamePS, int constBufFloat4SizePS)
	: constBufFloat4SizeVS_(constBufFloat4SizeVS)
	, constBufFloat4SizePS_(constBufFloat4SizePS)
	, texAddress_(TEXADDRESS::CLAMP)
{
	// 頂点シェーダのロード
	shaderVS_ = LoadVertexShader(
		(ResourceManager::PATH_SHADER + shaderFileNameVS).c_str());

	// 頂点シェーダー用の定数バッファを作成
	if (constBufFloat4SizeVS_ > 0)
	{
		assert(shaderVS_ != -1);
		constBufVS_ = CreateShaderConstantBuffer(sizeof(FLOAT4) * constBufFloat4SizeVS_);
	}

	// ピクセルシェーダのロード
	shaderPS_ = LoadPixelShader(
		(ResourceManager::PATH_SHADER + shaderFileNamePS).c_str());

	// ピクセルシェーダー用の定数バッファを作成
	if (constBufFloat4SizePS_ > 0)
	{
		assert(shaderPS_ != -1);
		constBufPS_ = CreateShaderConstantBuffer(sizeof(FLOAT4) * constBufFloat4SizePS_);
	}
}

ModelMaterial::~ModelMaterial(void)
{
	if (shaderVS_ != -1) { DeleteShader(shaderVS_); }
	if (constBufVS_ != -1) { DeleteShaderConstantBuffer(constBufVS_); }
	if (shaderPS_ != -1) { DeleteShader(shaderPS_); }
	if (constBufPS_ != -1) { DeleteShaderConstantBuffer(constBufPS_); }
}

void ModelMaterial::AddConstBufVS(const FLOAT4& constBuf)
{
	if (constBufFloat4SizeVS_ > static_cast<int>(constBufsVS_.size()))
	{
		constBufsVS_.emplace_back(constBuf);
	}
}

void ModelMaterial::AddConstBufPS(const FLOAT4& constBuf)
{
	if (constBufFloat4SizePS_ > static_cast<int>(constBufsPS_.size()))
	{
		constBufsPS_.emplace_back(constBuf);
	}
}

void ModelMaterial::SetConstBufVS(int index, const FLOAT4& constBuf)
{
	if (index < 0 || index >= static_cast<int>(constBufsVS_.size()))
	{
#ifdef _DEBUG
		OutputDebugString("\n指定されたキーは未割当です。\n");
#endif
		return;
	}

	constBufsVS_[index] = constBuf;
}

void ModelMaterial::SetConstBufPS(int index, const FLOAT4& constBuf)
{
	if (index < 0 || index >= static_cast<int>(constBufsPS_.size()))
	{
#ifdef _DEBUG
		OutputDebugString("\n指定されたキーは未割当です。\n");
#endif
		return;
	}

	constBufsPS_[index] = constBuf;
}

void ModelMaterial::SetTextureBuf(int slot, int texDiffuse)
{
	textures_.insert_or_assign(slot, texDiffuse);
}