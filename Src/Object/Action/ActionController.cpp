#include "../../Manager/SceneManager.h"
#include "../Common/AnimationController.h"
#include <DxLib.h>
#include "ActionController.h"

ActionController::ActionController(std::unique_ptr<AnimationController>& animation)
	: animation_(animation)
	, actionState_(ACTION_STATE::NONE)
{
}

void ActionController::SetAction(const std::string& actionName, const ActionParam& param
								 , std::unique_ptr<IActionCommand> command)
{
	if (actions_.contains(actionName))
	{
#ifdef _DEBUG
		OutputDebugString("\n同一番号の行動が既に登録されています！\n");
#endif
		return;
	}

	actions_.emplace(actionName, ActionEntry{ param, std::move(command) });
}

void ActionController::SetAction(const std::string& actionName, const ActionParam& param
								 , std::function<void(void)> _func)
{
	std::unique_ptr<IActionCommand> command;
	if (_func)
	{
		command = std::make_unique<FunctionActionCommand>(std::move(_func));
	}
	SetAction(actionName, param, std::move(command));
}

void ActionController::Active(const std::string& actionName)
{
	auto it = actions_.find(actionName);
	if (it == actions_.end())
	{
#ifdef _DEBUG
		std::string text = "\n有効にしようとした行動が見つかりませんでした。行動番号:";
		text += actionName;
		OutputDebugString(text.c_str());
#endif
		return;
	}

#ifdef _DEBUG
	if (actionState_ != ACTION_STATE::NONE)
	{
		OutputDebugString("\n行動中でしたが、行動を上書きしました。\n");
	}
#endif

	const ActionParam& param = it->second.param;

	actionState_ = ACTION_STATE::ACTION;
	curActionName_ = actionName;
	curTimeAction_ = param.timeActive;
	curTimeStopActive_ = param.timeStopTiming;
	curTimeActionActive_ = param.timeActionTiming;
	curTimeInput_ = param.timeInput;
}

bool ActionController::IsActiveInput(void) const
{
	// 行動していない、または入力時間が未割当の場合は false
	if (curActionName_ == "") { return false; }
	if (actions_.at(curActionName_).param.timeInput <= 0.0f) { return false; }

	return (curTimeInput_ <= 0.0f && actionState_ == ACTION_STATE::ACTION);
}

float ActionController::GetActionAllTime(const std::string& actionName) const
{
	ActionParam param = actions_.at(actionName).param;
	return (param.timeActive + param.timeEnd);
}

void ActionController::Update(void)
{
	if (curActionName_ == "" || actionState_ == ACTION_STATE::NONE) { return; }

	const bool isStop = (animation_ != nullptr && animation_->IsStop());

	if (!isStop)
	{
		curTimeAction_ -= SceneManager::GetInstance().GetDeltaTime();
	}

	if (actionState_ == ACTION_STATE::ACTION)
	{
		Update_Action();
	}
	else if (actionState_ == ACTION_STATE::END)
	{
		Update_End();
	}
}

void ActionController::Update_Action(void)
{
	float delta = SceneManager::GetInstance().GetDeltaTime();
	delta *= speedPlayBack_;
	const ActionEntry& entry = actions_.at(curActionName_);

	if (curTimeStopActive_ > 0.0f)
	{
		curTimeStopActive_ -= delta;

		// 一度だけ停止を実行
		if (curTimeStopActive_ <= 0.0f && animation_ != nullptr)
		{
			animation_->Stop(entry.param.timeStop);
		}
	}


	curTimeInput_ = ((curTimeInput_ > 0.0f) ? (curTimeInput_ - delta) : 0.0f);

	if (curTimeActionActive_ > 0.0f)
	{
		curTimeActionActive_ -= delta;

		// 一度だけコマンドを実行
		if (curTimeActionActive_ <= 0.0f && entry.command != nullptr)
		{
			entry.command->Execute();
		}
	}

	if (curTimeAction_ < 0.0f)
	{
		actionState_ = ACTION_STATE::END;
		curTimeAction_ = entry.param.timeEnd;
	}
}

void ActionController::Update_End(void)
{
	if (curTimeAction_ <= 0.0f)
	{
		actionState_ = ACTION_STATE::NONE;
		curActionName_ = "";
	}
}

void ActionController::DrawDebug(void)
{
#ifdef _DEBUG
	if (actionState_ == ACTION_STATE::NONE) { return; }

	DrawFormatString(0, 16, 0xffff00, "Action(type:%s, active: %.1f, input:%.1f, name:%c)"
		, (actionState_ == ACTION_STATE::ACTION) ? "ACTION" : "END"
		, curTimeAction_, curTimeInput_, curActionName_.c_str());
#endif
}
