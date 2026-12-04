#include "PixelRenderer.h"

PixelRenderer::PixelRenderer(PixelMaterial& pixelMaterial)
	: pixelMaterial_(pixelMaterial)
{
}

void PixelRenderer::MakeSquereVertex(Vector2 pos, Vector2 size)
{
	pos_ = pos;
	size_ = size;

	int cnt = 0;
	const float sX = static_cast<float>(pos.x);
	const float sY = static_cast<float>(pos.y);
	const float eX = static_cast<float>(pos.x + size.x);
	const float eY = static_cast<float>(pos.y + size.y);

	// 全頂点の共通パラメータ初期化
	for (int i = 0; i < NUM_VERTEX; i++)
	{
		vertexs_[i].rhw = 1.0f;
		vertexs_[i].dif = GetColorU8(255, 255, 255, 255);
		vertexs_[i].spc = GetColorU8(255, 255, 255, 255);
		vertexs_[i].su = 0.0f;
		vertexs_[i].sv = 0.0f;
	}

	// 左上
	vertexs_[cnt].pos = VGet(sX, sY, 0.0f);
	vertexs_[cnt].u = 0.0f;
	vertexs_[cnt].v = 0.0f;
	cnt++;

	// 右上
	vertexs_[cnt].pos = VGet(eX, sY, 0.0f);
	vertexs_[cnt].u = 1.0f;
	vertexs_[cnt].v = 0.0f;
	cnt++;

	// 右下
	vertexs_[cnt].pos = VGet(eX, eY, 0.0f);
	vertexs_[cnt].u = 1.0f;
	vertexs_[cnt].v = 1.0f;
	cnt++;

	// 左下
	vertexs_[cnt].pos = VGet(sX, eY, 0.0f);
	vertexs_[cnt].u = 0.0f;
	vertexs_[cnt].v = 1.0f;

	/*
	　～～～～～～
		0-----1
		|     |
		|     |
		3-----2
	　～～～～～～
		0-----1
		|  ／
		|／
		3
	　～～～～～～
			  1
		   ／ |
		 ／   |
		3-----2
	　～～～～～～
	*/

	// 頂点インデックス
	cnt = 0;
	indexes_[cnt++] = 0;
	indexes_[cnt++] = 1;
	indexes_[cnt++] = 3;

	indexes_[cnt++] = 1;
	indexes_[cnt++] = 2;
	indexes_[cnt++] = 3;
}

void PixelRenderer::MakeSquereVertex(void)
{
	MakeSquereVertex(pos_, size_);
}

void PixelRenderer::Draw(void)
{
	// ピクセルシェーダ設定
	SetUsePixelShader(pixelMaterial_.GetShader());

	// ピクセルシェーダにテクスチャを転送
	const auto& textures = pixelMaterial_.GetTextures();
	const int texCount = static_cast<int>(textures.size());
	for (int i = 0; i < texCount; i++)
	{
		SetUseTextureToShader(i, textures[i]);
	}

	// 定数バッファ更新
	const int constBuf = pixelMaterial_.GetConstBuf();
	if (constBuf != -1)
	{
		FLOAT4* constBufsPtr = static_cast<FLOAT4*>(GetBufferShaderConstantBuffer(constBuf));
		const auto& constBufs = pixelMaterial_.GetConstBufs();
		if (constBufsPtr != nullptr)
		{
			const size_t bufCount = constBufs.size();
			for (size_t i = 0; i < bufCount; i++)
			{
				constBufsPtr[i] = constBufs[i];
			}
		}

		// 定数バッファを更新して書き込んだ内容を反映する
		UpdateShaderConstantBuffer(constBuf);

		// 定数バッファをピクセルシェーダー用定数バッファレジスタにセット
		SetShaderConstantBuffer(
			constBuf, DX_SHADERTYPE_PIXEL, CONSTANT_BUF_SLOT_BEGIN_PS);
	}

	// テクスチャアドレスタイプを変更
	const int texAType = static_cast<int>(pixelMaterial_.GetTextureAddress());
	SetTextureAddressModeUV(texAType, texAType);

	// 描画
	DrawPolygonIndexed2DToShader(vertexs_, NUM_VERTEX, indexes_, NUM_POLYGON);

	// テクスチャアドレスタイプを元に戻す
	SetTextureAddressModeUV(DX_TEXADDRESS_CLAMP, DX_TEXADDRESS_CLAMP);

	// テクスチャ解除
	for (int i = 0; i < texCount; i++)
	{
		SetUseTextureToShader(i, -1);
	}

	// ピクセルシェーダ解除
	SetUsePixelShader(-1);

	// オリジナルシェーダ設定(OFF)
	MV1SetUseOrigShader(false);
}

void PixelRenderer::Draw(int x, int y)
{
	pos_.x = x;
	pos_.y = y;
	MakeSquereVertex();
	Draw();
}
