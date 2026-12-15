#include "../../Manager/SceneManager.h"
#include "../Common/AnimationController.h"
#include "../../Common/Vector2.h"
#include <DxLib.h>
#include "ActionController.h"

ActionController::ActionController(std::unique_ptr<AnimationController>& animation)
	: animation_(animation)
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

	const ActionParam& param = it->second.param;

	curActionName_ = actionName;
	curTimeAction_ = param.timeActive;
	curTimeTimingActive_ = param.timeActionTiming;
	curTimeInput_ = param.timeInput;
}

bool ActionController::IsActiveInput(void) const
{
	// 行動していない、または入力時間が未割当の場合は false
	if (curActionName_ == "") { return false; }
	if (actions_.at(curActionName_).param.timeInput <= 0.0f) { return false; }

	return (curTimeInput_ <= 0.0f && curTimeAction_ > 0.0f);
}

float ActionController::GetActionTime(const std::string& actionName) const
{
	ActionParam param = actions_.at(actionName).param;
	return param.timeActive;
}

void ActionController::Update(void)
{
	if (curActionName_ == "" || curTimeAction_ <= 0.0f) { return; }

	const bool isStop = (animation_ != nullptr && animation_->IsStop());

	if (!isStop)
	{
		curTimeAction_ -= SceneManager::GetInstance().GetDeltaTime();
	}

	Update_Action();
}

void ActionController::Update_Action(void)
{
	float delta = SceneManager::GetInstance().GetDeltaTime();
	delta *= speedPlayBack_;

	// 入力有効時間
	curTimeInput_ = ((curTimeInput_ > 0.0f) ? (curTimeInput_ - delta) : 0.0f);
	
	if (curTimeTimingActive_ >= 0.0f)
	{
		const ActionEntry& entry = actions_.at(curActionName_);

		curTimeTimingActive_ -= delta;

		// 一度だけコマンドを実行
		if (curTimeTimingActive_ < 0.0f && entry.command != nullptr)
		{
			entry.command->Execute();
		}
	}

	if (curTimeAction_ < 0.0f)
	{
		ResetAction();
	}
}

void ActionController::ResetAction(void)
{
	curActionName_ = "";

	curTimeAction_ = 0.0f;
	curTimeTimingActive_ = 0.0f;
	curTimeInput_ = 0.0f;
}

void ActionController::DrawDebug(const Vector2& drawPos)
{
#ifdef _DEBUG
	if (curTimeAction_ <= 0.0f) { return; }

	DrawFormatString(drawPos.x, drawPos.y, 0xffff00, "Action(name:%s, 全時間: %.1f, 行動有効: %.1f, 入力有効:%.1f)"
		, curActionName_.c_str(), curTimeAction_, curTimeTimingActive_, curTimeInput_);
#endif
}
