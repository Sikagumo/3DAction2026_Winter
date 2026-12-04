#pragma once
#include <string>
#include <map>
#include <memory>
#include <functional>
#include "ActionCommand.h"

class AnimationController;

/// @brief 行動コントローラ
class ActionController
{
public:

	/// @brief 行動状態
	enum class ACTION_STATE
	{
		NONE = -1, // 無効状態
		ACTION,    // 行動中
		END,       // 終了状態
	};

	/// @brief 行動パラメータ(秒)
	struct ActionParam
	{
		// 行動名
		std::string name = "";

		// 有効時間
		float timeActive = 0.0f;

		// 行動(コマンド実行)までの時間
		float timeActionTiming = 0.0f;

		// 行動終了後の時間
		float timeEnd = 0.0f;

		// 停止する時間
		float timeStop = 0.0f;

		// 停止までの時間
		float timeStopTiming = 0.0f;

		// 次の入力までの時間(コンボ用)
		float timeInput = 0.0f;
	};

	/// @brief コンストラクタ
	/// @param animation アニメーション管理クラス
	ActionController(std::unique_ptr<AnimationController>& animation);

	/// @brief デストラクタ
	~ActionController(void) = default;

	void Update(void);
	void DrawDebug(void);

	/// @brief 行動の登録(コマンド所有版)
	/// @param actionName 行動名
	/// @param param 
	/// @param command 
	void SetAction(const std::string& actionName, const ActionParam& param
		, std::unique_ptr<IActionCommand> command);

	/// @brief 行動の登録(std::function版。std::bindからの移行用)
	/// @param actionName 行動名
	/// @param param 
	/// @param function 
	void SetAction(const std::string& actionName, const ActionParam& param
		, std::function<void(void)> function);

	/// @brief 登録した行動を開始する
	/// @param actionName 行動名
	void Active(const std::string& actionName);

	/// @brief 入力可能か否か
	bool IsActiveInput(void) const;

	/// @brief 行動中か否か
	bool IsActiveAction(void) const { return (curActionName_ != ""); }

	/// @brief 現在の行動番号を取得
	const std::string& GetCurActionName(void) const { return curActionName_; }

	/// @brief コマンド実行が済んでいるか否か
	bool IsEndActionActive(void) const { return (curTimeActionActive_ <= 0.0f); }

	/// @brief 行動が終了しているか否か
	bool IsActionEnd(void)const { return (actionState_ != ACTION_STATE::ACTION && curTimeAction_ <= 0.0f); }

	ACTION_STATE GetActionState(void) const { return actionState_; }

	void SetSpeedPlayBack(float speedPlayBack) { speedPlayBack_ = speedPlayBack; }

	/// @brief 指定した行動の総行動時間
	/// @param actionName 指定番号
	float GetActionAllTime(const std::string& actionName)const;


private:

	struct ActionEntry
	{
		ActionParam param;
		std::unique_ptr<IActionCommand> command;
	};

	std::map<std::string, ActionEntry> actions_;

	std::unique_ptr<AnimationController>& animation_;

	// 行動再生速度倍率
	float speedPlayBack_ = 1.0f;

	// 現在の行動状態
	ACTION_STATE actionState_;

	// 現在の行動名
	std::string curActionName_ = "";

	// 有効時間
	float curTimeAction_ = 0.0f;

	// 行動までの時間
	float curTimeActionActive_ = 0.0f;

	// 次の入力までの有効時間
	float curTimeInput_ = 0.0f;

	// 停止までの時間
	float curTimeStopActive_ = 0.0f;

	/// @brief 行動中状態の更新
	void Update_Action(void);

	/// @brief 終了中状態の更新
	void Update_End(void);
};
