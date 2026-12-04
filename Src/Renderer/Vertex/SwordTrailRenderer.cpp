#include "SwordTrailRenderer.h"
#include "../../Manager/ResourceManager.h"
#include <algorithm>
#include <cassert>

namespace
{
	constexpr float FADE_IN_SPEED = 15.0f;
	constexpr float FADE_OUT_SPEED = 6.5f;
}

SwordTrailRenderer::SwordTrailRenderer(const COLOR_F& color, float taperRate)
	: color_(color)
	, taperRate_(taperRate)
{
}

SwordTrailRenderer::~SwordTrailRenderer(void)
{
	if (shaderVS_ != -1) { DeleteShader(shaderVS_); }
	if (shaderPS_ != -1) { DeleteShader(shaderPS_); }
	if (constBufVS_ != -1) { DeleteShaderConstantBuffer(constBufVS_); }
}

void SwordTrailRenderer::Initialize(void)
{
	shaderVS_ = LoadVertexShader((ResourceManager::PATH_SHADER + "SwordTrailVS.cso").c_str());
	shaderPS_ = LoadPixelShader((ResourceManager::PATH_SHADER + "SwordTrailPS.cso").c_str());
	assert(shaderVS_ != -1 && shaderPS_ != -1);

	constBufVS_ = CreateShaderConstantBuffer(sizeof(FLOAT4) * CONST_BUF_FLOAT4_SIZE);

	BuildStaticGrid();
}

void SwordTrailRenderer::BuildStaticGrid(void)
{
	// 頂点座標自体は頂点シェーダ(SwordTrailVS.hlsl)側で履歴配列から算出するため、
	// CPU側では u(時間方向 0～1) と v(根元0～切っ先1) を持つ静的グリッドを1度だけ作る
	vertices_.resize((MESH_DIV_NUM + 1) * 2);
	for (int i = 0; i <= MESH_DIV_NUM; ++i)
	{
		const float u = static_cast<float>(i) / static_cast<float>(MESH_DIV_NUM);

		for (int side = 0; side < 2; ++side)
		{
			VERTEX3DSHADER& vert = vertices_[i * 2 + side];
			vert = {};
			vert.pos = VGet(0.0f, 0.0f, 0.0f);
			vert.spos = { 0.0f, 0.0f, 0.0f, 1.0f };
			vert.norm = VGet(0.0f, 1.0f, 0.0f);
			vert.dif = GetColorU8(255, 255, 255, 255);
			vert.spc = GetColorU8(0, 0, 0, 0);
			vert.u = u;
			vert.v = static_cast<float>(side); // 0.0f:根元, 1.0f:切っ先
		}
	}

	indices_.clear();
	indices_.reserve(MESH_DIV_NUM * 6);
	for (int i = 0; i < MESH_DIV_NUM; ++i)
	{
		const unsigned short r0 = static_cast<unsigned short>(i * 2);
		const unsigned short t0 = static_cast<unsigned short>(i * 2 + 1);
		const unsigned short r1 = static_cast<unsigned short>((i + 1) * 2);
		const unsigned short t1 = static_cast<unsigned short>((i + 1) * 2 + 1);

		indices_.push_back(r0);
		indices_.push_back(t0);
		indices_.push_back(r1);

		indices_.push_back(t0);
		indices_.push_back(t1);
		indices_.push_back(r1);
	}
}

void SwordTrailRenderer::Reset(const VECTOR& rootPos, const VECTOR& tipPos)
{
	const FLOAT4 root4 = { rootPos.x, rootPos.y, rootPos.z, 1.0f };
	const FLOAT4 tip4 = { tipPos.x, tipPos.y, tipPos.z, 1.0f };

	rootHistory_.fill(root4);
	tipHistory_.fill(tip4);
	alpha_ = 0.0f;
	isInitializedPos_ = true;
}

void SwordTrailRenderer::Update(const VECTOR& rootPos, const VECTOR& tipPos, bool isSlashing, float deltaTime)
{
	if (!isInitializedPos_)
	{
		Reset(rootPos, tipPos);
	}

	// 古い履歴を後ろへ1つずつずらし、[0]に最新フレームの刀座標を格納する
	for (int i = TRAIL_NODE_MAX - 1; i > 0; --i)
	{
		rootHistory_[i] = rootHistory_[i - 1];
		tipHistory_[i] = tipHistory_[i - 1];
	}
	rootHistory_[0] = { rootPos.x, rootPos.y, rootPos.z, 1.0f };
	tipHistory_[0] = { tipPos.x, tipPos.y, tipPos.z, 1.0f };

	// 斬撃中は素早く表示し、振り終わり後は余韻を残してフェードアウト
	if (isSlashing)
	{
		alpha_ = (std::min)(1.0f, alpha_ + deltaTime * FADE_IN_SPEED);
	}
	else
	{
		alpha_ = (std::max)(0.0f, alpha_ - deltaTime * FADE_OUT_SPEED);
	}
}

void SwordTrailRenderer::Draw(void)
{
	if (alpha_ <= 0.01f || shaderVS_ == -1 || shaderPS_ == -1 || constBufVS_ == -1)
	{
		return;
	}

	FLOAT4* cb = static_cast<FLOAT4*>(GetBufferShaderConstantBuffer(constBufVS_));
	if (cb != nullptr)
	{
		for (int i = 0; i < TRAIL_NODE_MAX; ++i)
		{
			cb[i] = rootHistory_[i];
			cb[TRAIL_NODE_MAX + i] = tipHistory_[i];
		}
		cb[TRAIL_NODE_MAX * 2] = { color_.r, color_.g, color_.b, color_.a * alpha_ };
		cb[TRAIL_NODE_MAX * 2 + 1] = { taperRate_, 0.0f, 0.0f, 0.0f };
	}

	UpdateShaderConstantBuffer(constBufVS_);
	SetShaderConstantBuffer(constBufVS_, DX_SHADERTYPE_VERTEX, CONSTANT_BUF_SLOT_VS);

	SetUseVertexShader(shaderVS_);
	SetUsePixelShader(shaderPS_);

	SetUseZBuffer3D(TRUE);
	SetWriteZBuffer3D(FALSE);
	SetUseBackCulling(FALSE);
	SetDrawBlendMode(DX_BLENDMODE_ADD, 255);

	DrawPolygonIndexed3DToShader(
		vertices_.data(),
		static_cast<int>(vertices_.size()),
		indices_.data(),
		MESH_DIV_NUM * 2);

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetUseBackCulling(TRUE);
	SetWriteZBuffer3D(TRUE);

	SetShaderConstantBuffer(-1, DX_SHADERTYPE_VERTEX, CONSTANT_BUF_SLOT_VS);
	SetUseVertexShader(-1);
	SetUsePixelShader(-1);
}
