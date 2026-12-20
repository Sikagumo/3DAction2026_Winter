#pragma once
#include <DxLib.h>
#include <vector>
#include <map>
#include <memory>
#include "../Utility/UtilityMath.h"
class ResourceManager;

class EffectController
{
public:

	//エフェクトの種別
	enum class EFFECT_TYPE
	{
		NONE = -1,

		STABBING_STAND, // その場突き刺し
		STABBING_HOLD,  // 突進突き刺し
		DODGE,          // 回避
		DEFENSE,        // 防御
		DAMAGE,         // ダメージ
		PARRY,          // 受け流し
		SLAM_DOWN,      // 叩きつけ
		RECOVERY,       // 回復
	};

	/// @brief デフォルトコンストラクタ
	EffectController(void);

	/// @brief デストラクタ
	~EffectController(void);

	void Load(void);

	/// @brief 初期化処理
	void Initialize(void);

	/// @brief 更新処理
	void Update(void);

	/// @brief 解放処理
	void Release(void);

	/// @brief エフェクト登録処理
	/// @param type エフェクトの種類
	/// @param resource リソース識別番号(ResourceManager::SRC)
	void SetEffect(EFFECT_TYPE type, int resource);

	/// @brief エフェクト再生処理
	/// @param type エフェクトの種類
	/// @param pos 位置
	/// @param aliveTime 有効時間
	/// @param scale スケール
	/// @param angle 回転
	/// @return 再生開始時、true
	bool Play(EFFECT_TYPE type, const VECTOR& pos, float aliveTime
			, float scale = 1.0f, const VECTOR& angle = UtilityMath::VECTOR_ZERO);

	/// @brief エフェクト停止処理
	/// @param type エフェクトの種類
	void StopEffect(EFFECT_TYPE type);

private:

	struct Effect
	{
		VECTOR pos = UtilityMath::VECTOR_ZERO;
		VECTOR scale = UtilityMath::VECTOR_ONE;
		VECTOR angle = UtilityMath::VECTOR_ZERO;

		int src = -1;
		int handle = -1;
		int playId = -1;
		EFFECT_TYPE type = EFFECT_TYPE::NONE;
		float aliveTime = 0.0f; // 有効時間
	};
	std::map<EFFECT_TYPE, std::unique_ptr<Effect>> effects_;

	/// @brief エフェクト一括登録処理
	void SetEffects(void);

	bool GetIsEffectAlive(EFFECT_TYPE type) const;

	void UpdateEffect(EFFECT_TYPE type, Effect& effect);
};
