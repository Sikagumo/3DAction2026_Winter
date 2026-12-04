#include "ModelRenderer.h"

ModelRenderer::ModelRenderer(int& modelId, ModelMaterial& modelMaterial)
	: modelId_(modelId)
	, modelMaterial_(modelMaterial)
{
}

void ModelRenderer::Draw(void)
{
	// オリジナルシェーダ設定(ON)
	MV1SetUseOrigShader(true);

	// シェーダ設定(頂点・ピクセル)
	SetReserveVS();
	SetReservePS();

	// テクスチャアドレスタイプを変更
	const int texAType = static_cast<int>(modelMaterial_.GetTextureAddress());
	SetTextureAddressModeUV(texAType, texAType);

	// 描画
	MV1DrawModel(modelId_);

	// テクスチャアドレスタイプを元に戻す
	SetTextureAddressModeUV(DX_TEXADDRESS_CLAMP, DX_TEXADDRESS_CLAMP);

	// 後始末
	ApplyTextures(false);
	SetUseVertexShader(-1);
	SetUsePixelShader(-1);
	MV1SetUseOrigShader(false);
}

void ModelRenderer::SetReserveVS(void)
{
	ApplyConstantBuffer(
		modelMaterial_.GetConstBufVS(),
		modelMaterial_.GetConstBufsVS(),
		DX_SHADERTYPE_VERTEX,
		CONSTANT_BUF_SLOT_BEGIN_VS);

	// 頂点シェーダー設定
	SetUseVertexShader(modelMaterial_.GetShaderVS());
}

void ModelRenderer::SetReservePS(void)
{
	ApplyTextures(true);

	ApplyConstantBuffer(
		modelMaterial_.GetConstBufPS(),
		modelMaterial_.GetConstBufsPS(),
		DX_SHADERTYPE_PIXEL,
		CONSTANT_BUF_SLOT_BEGIN_PS);

	// ピクセルシェーダー設定
	SetUsePixelShader(modelMaterial_.GetShaderPS());
}

void ModelRenderer::ApplyConstantBuffer(int constBufHandle, const std::vector<FLOAT4>& constBufs, int shaderType, int slot) const
{
	if (constBufHandle == -1) { return; }

	FLOAT4* constBufsPtr = static_cast<FLOAT4*>(GetBufferShaderConstantBuffer(constBufHandle));
	if (constBufsPtr != nullptr)
	{
		const size_t size = constBufs.size();
		for (size_t i = 0; i < size; i++)
		{
			constBufsPtr[i] = constBufs[i];
		}
	}

	// 定数バッファを更新してシェーダに割り当てる
	UpdateShaderConstantBuffer(constBufHandle);
	SetShaderConstantBuffer(constBufHandle, shaderType, slot);
}

void ModelRenderer::ApplyTextures(bool isBind) const
{
	const auto& textures = modelMaterial_.GetTextures();
	if (textures.empty())
	{
		// 前回使用分のテクスチャを引き継がないようにクリア
		SetUseTextureToShader(0, -1);
		return;
	}

	for (const auto& [slot, handle] : textures)
	{
		SetUseTextureToShader(slot, isBind ? handle : -1);
	}
}
