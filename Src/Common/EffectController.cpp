#include "EffectController.h"
#include <DxLib.h>
#include <EffekseerForDXLib.h>
#include <cassert>
#include <map>
#include <memory>
#include "../Manager/ResourceManager.h"
#include "../Manager/Resource.h"
#include "../Manager/SceneManager.h"


EffectController::EffectController(void)
{
	effects_.clear();
}

EffectController::~EffectController(void)
{
	Release();
}

void EffectController::Load(void)
{
	auto& res = ResourceManager::GetInstance();
	res.LoadHandleId(ResourceManager::SRC::EFFECT_STABBING_STAND);
	res.LoadHandleId(ResourceManager::SRC::EFFECT_STABBING_HOLD);
	res.LoadHandleId(ResourceManager::SRC::EFFECT_SLAMDOWN);
	res.LoadHandleId(ResourceManager::SRC::EFFECT_HIT_DEFENSE);
	res.LoadHandleId(ResourceManager::SRC::EFFECT_HIT_PARRY);
	res.LoadHandleId(ResourceManager::SRC::EFFECT_HIT_DAMAGE);
	res.LoadHandleId(ResourceManager::SRC::EFFECT_RECOVERY);
}

void EffectController::Initialize(void)
{
	effects_.clear();

	// 各エフェクト割り当て
	SetEffects();
}

void EffectController::SetEffects(void)
{
	using RESOURCE = ResourceManager::SRC;

	// エフェクトを登録
	SetEffect(EFFECT_TYPE::STABBING_STAND, static_cast<int>(RESOURCE::EFFECT_STABBING_STAND));
	SetEffect(EFFECT_TYPE::STABBING_HOLD, static_cast<int>(RESOURCE::EFFECT_STABBING_HOLD));
	SetEffect(EFFECT_TYPE::DEFENSE, static_cast<int>(RESOURCE::EFFECT_HIT_DEFENSE));
	SetEffect(EFFECT_TYPE::PARRY, static_cast<int>(RESOURCE::EFFECT_HIT_PARRY));
	SetEffect(EFFECT_TYPE::DAMAGE, static_cast<int>(RESOURCE::EFFECT_HIT_DAMAGE));
	SetEffect(EFFECT_TYPE::SLAM_DOWN, static_cast<int>(RESOURCE::EFFECT_SLAMDOWN));
	SetEffect(EFFECT_TYPE::RECOVERY, static_cast<int>(RESOURCE::EFFECT_RECOVERY));
}

void EffectController::SetEffect(EFFECT_TYPE type, int resource)
{
	if (type == EFFECT_TYPE::NONE) { return; }

	std::unique_ptr<Effect> res = std::make_unique<Effect>();
	res->type = type;
	res->handle = ResourceManager::GetInstance().LoadHandleId(static_cast<ResourceManager::SRC>(resource));
	effects_.emplace(type, std::move(res));
}

void EffectController::Update(void)
{
	if (effects_.empty()) { return; }

	for (auto& [type, effect] : effects_)
	{
		if (effect == nullptr) { continue; }
		UpdateEffect(type, *effect);
	}
}

void EffectController::Release(void)
{
	if (effects_.empty()) { return; }

	for (auto& [type, effect] : effects_)
	{
		if (effect != nullptr && effect->playId != -1)
		{
			StopEffekseer3DEffect(effect->playId);
		}
	}

	effects_.clear();
}

void EffectController::StopEffect(EFFECT_TYPE type)
{
	const auto it = effects_.find(type);
	if (it == effects_.end() || it->second == nullptr) { return; }

	if (it->second->playId != -1)
	{
		// エフェクト停止
		StopEffekseer3DEffect(it->second->playId);
		it->second->playId = -1;
	}
	it->second->aliveTime = 0.0f;
}

bool EffectController::Play(EFFECT_TYPE type, const VECTOR& pos, float aliveTime, float scale, const VECTOR& angle)
{
	const auto findEffect = effects_.find(type);
	if (findEffect == effects_.end() || findEffect->second == nullptr)
	{
#ifdef _DEBUG
		assert(false && "\n再生するエフェクトが割り当てられていません\n");
#endif
		return false;
	}

	Effect& effect = *findEffect->second;

	// 未読み込みなら遅延ロード
	if (effect.handle == -1 && effect.src != -1)
	{
		effect.handle = ResourceManager::GetInstance().LoadHandleId(static_cast<ResourceManager::SRC>(effect.src));
	}
	if (effect.handle == -1) { return false; }

	// 再生中であれば停止してから再生し直す
	if (effect.playId != -1)
	{
		StopEffekseer3DEffect(effect.playId);
	}

	effect.pos = pos;
	effect.scale = VGet(scale, scale, scale);
	effect.angle = angle;
	effect.aliveTime = aliveTime;

	// エフェクト再生
	effect.playId = PlayEffekseer3DEffect(effect.handle);

	// 再生したエフェクトのパラメータ割り当て
	SetScalePlayingEffekseer3DEffect(effect.playId,
		effect.scale.x,
		effect.scale.y,
		effect.scale.z);

	SetRotationPlayingEffekseer3DEffect(effect.playId,
		effect.angle.x,
		effect.angle.y,
		effect.angle.z);

	SetPosPlayingEffekseer3DEffect(effect.playId,
		effect.pos.x,
		effect.pos.y,
		effect.pos.z);

	return true;
}

bool EffectController::GetIsEffectAlive(EFFECT_TYPE type) const
{
	const auto it = effects_.find(type);
	if (it == effects_.end() || it->second == nullptr) { return false; }

	return (it->second->aliveTime > 0.0f &&
			it->second->handle != -1);
}

void EffectController::UpdateEffect(EFFECT_TYPE type, Effect& effect)
{
	// エフェクト終了時、処理終了
	if (!GetIsEffectAlive(type)) { return; }

	// 生存時間更新
	effect.aliveTime -= SceneManager::GetInstance().GetDeltaTime();

	// エフェクト停止
	if (effect.aliveTime <= 0.0f)
	{
		StopEffect(type);
	}
}
