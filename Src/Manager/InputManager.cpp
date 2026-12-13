#ifdef _DEBUG
#include "../UI/ImGuiWrapper.h"
#endif
#include "InputManager.h"
#include <DxLib.h>

InputManager* InputManager::instance_ = nullptr;

void InputManager::CreateInstance(void)
{
	if (instance_ == nullptr)
	{
		instance_ = new InputManager();
	}

	instance_->Initialize();
}

InputManager::InputManager(void):
	input_(nullptr)
{
	triggerMap_.clear();
	funcNewMap_.clear();
	funcTrgDownMap_.clear();
	funcTrgUpMap_.clear();
}

void InputManager::Initialize(void)
{
	// 入力判定処理の生成と初期化
	input_ = std::make_unique<Input>();
	input_->Initialize();

	// 入力状況に応じたトリガーの登録
	using BTN   = Input::JOYPAD_BTN;
	using STICK = Input::JOYPAD_STICK;
	using MOUSE = Input::MOUSE;

	// プレイヤー移動
	RegisterTrigger(TYPE::PLAYER_MOVE_RIGHT, { KEY_INPUT_D }, { }, { STICK::L_STICK_RIGHT });
	RegisterTrigger(TYPE::PLAYER_MOVE_LEFT, { KEY_INPUT_A }, { }, { STICK::L_STICK_LEFT });
	RegisterTrigger(TYPE::PLAYER_MOVE_BACK, { KEY_INPUT_W }, { }, { STICK::L_STICK_UP });
	RegisterTrigger(TYPE::PLAYER_MOVE_FRONT, { KEY_INPUT_S }, { }, { STICK::L_STICK_DOWN });

	// プレイヤー回転
	RegisterTrigger(TYPE::PLAYER_ROTATION_UP, { KEY_INPUT_UP }, { }, { STICK::R_STICK_UP }, MOUSE::MOVE_UP);
	RegisterTrigger(TYPE::PLAYER_ROTATION_DOWN, { KEY_INPUT_DOWN }, { }, { STICK::R_STICK_DOWN }, MOUSE::MOVE_DOWN);
	RegisterTrigger(TYPE::PLAYER_ROTATION_LEFT, { KEY_INPUT_LEFT }, { }, { STICK::R_STICK_LEFT }, MOUSE::MOVE_LEFT);
	RegisterTrigger(TYPE::PLAYER_ROTATION_RIGHT, { KEY_INPUT_RIGHT }, { }, { STICK::R_STICK_RIGHT }, MOUSE::MOVE_RIGHT);

	RegisterTrigger(TYPE::PLAYER_ATTACK_LIGHT, { }, { BTN::RB_TOP }, { }, MOUSE::CLICK_LEFT);
	RegisterTrigger(TYPE::PLAYER_ATTACK_HEAVY, { KEY_INPUT_R }, { BTN::RB_RIGHT }, { });
	RegisterTrigger(TYPE::PLAYER_DASH, { KEY_INPUT_LSHIFT, KEY_INPUT_RSHIFT, }, { BTN::L_STICK }, { });
	RegisterTrigger(TYPE::PLAYER_DEFENSE, { }, { BTN::RB_LEFT }, { }, MOUSE::CLICK_RIGHT);
	RegisterTrigger(TYPE::PLAYER_DODGE, { KEY_INPUT_SPACE }, { BTN::RB_BOTTOM }, { });
	RegisterTrigger(TYPE::PLAYER_RECOVERY, { KEY_INPUT_E }, { BTN::CROSS_TOP }, { });

	RegisterTrigger(TYPE::CAMERA_TILT_UP, { }, { }, { STICK::R_STICK_UP }, MOUSE::MOVE_UP);
	RegisterTrigger(TYPE::CAMERA_TILT_DOWN, { }, { }, { STICK::R_STICK_DOWN }, MOUSE::MOVE_DOWN);
	RegisterTrigger(TYPE::CAMERA_PAN_LEFT, { }, { }, { STICK::R_STICK_LEFT }, MOUSE::MOVE_LEFT);
	RegisterTrigger(TYPE::CAMERA_PAN_RIGHT, { }, { }, { STICK::R_STICK_RIGHT }, MOUSE::MOVE_RIGHT);
	RegisterTrigger(TYPE::CAMERA_LOCKON, { }, { BTN::R_STICK }, { }, MOUSE::CLICK_MIDDLE);
	RegisterTrigger(TYPE::CAMERA_TARGET_LEFT, { }, { BTN::L_BUTTON }, { }, MOUSE::WHEEL_BACK);
	RegisterTrigger(TYPE::CAMERA_TARGET_RIGHT, { }, { BTN::R_BUTTON }, { }, MOUSE::WHEEL_FRONT);

	// メニュー操作
	RegisterTrigger(TYPE::SELECT_LEFT,  { KEY_INPUT_A, KEY_INPUT_LEFT },  { BTN::L_BUTTON }, { STICK::L_STICK_LEFT });
	RegisterTrigger(TYPE::SELECT_RIGHT, { KEY_INPUT_D, KEY_INPUT_RIGHT }, { BTN::R_BUTTON}, { STICK::L_STICK_RIGHT });
	RegisterTrigger(TYPE::SELECT_UP,    { KEY_INPUT_W, KEY_INPUT_UP },    { BTN::L_BUTTON }, { STICK::L_STICK_UP });
	RegisterTrigger(TYPE::SELECT_DOWN,  { KEY_INPUT_S, KEY_INPUT_DOWN },  { BTN::R_BUTTON }, { STICK::L_STICK_DOWN });
	RegisterTrigger(TYPE::SELECT_DECISION, { KEY_INPUT_SPACE, KEY_INPUT_RETURN  }, { BTN::RB_RIGHT, BTN::START, BTN::RB_BOTTOM }, { STICK::MAX }, MOUSE::CLICK_LEFT);
	RegisterTrigger(TYPE::SELECT_CANCEL,   { KEY_INPUT_BACK },                     { BTN::RB_RIGHT }, { });
	RegisterTrigger(TYPE::PAUSE,           { KEY_INPUT_ESCAPE, KEY_INPUT_BACK },   { BTN::SELECT }, { });


	RegisterTrigger(TYPE::DEBUG_MODE, { KEY_INPUT_TAB }, { }, { });
	RegisterTrigger(TYPE::DEBUG_SCENE_CHANGE, { KEY_INPUT_RSHIFT }, { }, { });
	RegisterTrigger(TYPE::DEBUG_CLICK_LEFT, { }, { }, { }, Input::MOUSE::CLICK_LEFT);
	RegisterTrigger(TYPE::DEBUG_CLICK_RIGHT, { }, { }, { }, Input::MOUSE::CLICK_RIGHT);

	// カーソル非表示
	ShowCursor(FALSE);
}

void InputManager::Update(void)
{
	input_->Update();
}

void InputManager::Release(void)
{
	triggerMap_.clear();
	funcNewMap_.clear();
	funcTrgDownMap_.clear();
	funcTrgUpMap_.clear();
	input_->Release();
}
void InputManager::DestroyInstance(void)
{
	instance_->Release();

	delete instance_;
}

bool InputManager::IsNew(const TYPE type, const Input::JOYPAD_NO padNo)
{
	for (auto& func : funcNewMap_[type])
	{
		if (func(type, padNo))
		{
			return true;
		}
	}
	return false;
}

bool InputManager::IsTrgDown(const TYPE type, const Input::JOYPAD_NO padNo)
{
	for (auto& func : funcTrgDownMap_[type])
	{
		if (func(type, padNo))
		{
			return true;
		}
	}
	return false;
}

bool InputManager::IsTrgUp(const TYPE type, const Input::JOYPAD_NO padNo)
{
	for (auto& func : funcTrgUpMap_[type])
	{
		if (func(type, padNo))
		{
			return true;
		}
	}
	return false;
}

void InputManager::SetMousePos(const Vector2& pos)
{
	input_->SetMousePos(pos);
}

void InputManager::SetCursorMode(Input::CURSOR_MODE mode)
{
	input_->SetCursorMode(mode);
}

Vector2 InputManager::GetMousePos(void) const
{
	return input_->GetMousePos();
}
Vector2 InputManager::GetMouseMove(void) const
{
	return input_->GetMousePosDistance();
}

Vector2 InputManager::GetKnockLStickSize(Input::JOYPAD_NO num) const
{
	auto padInfo = input_->GetJPadInputState(num);

	return Vector2(padInfo.AKeyLX, padInfo.AKeyLY);
}
Vector2 InputManager::GetKnockRStickSize(Input::JOYPAD_NO num) const
{
	auto padInfo = input_->GetJPadInputState(num);
	return Vector2(padInfo.AKeyRX, padInfo.AKeyRY);
}

VECTOR InputManager::GetDirXZ_LStick(Input::JOYPAD_NO num, float threshold) const
{
	VECTOR ret = {};

	// 指定のコントローラ未割当時、ゼロを返す
	if (GetJoypadNum() <= static_cast<int>(num)) { return ret; }

	auto padInfo = input_->GetJPadInputState(num);

	float dirX = static_cast<float>(padInfo.AKeyLX);
	float dirZ = static_cast<float>(padInfo.AKeyLY);

	// 平方根により、おおよその最大値が1.0となる
	float len = sqrtf((dirX * dirX) + (dirZ * dirZ));
	if (len < threshold)
	{
		return ret;
	}

	// デッドゾーン境界から再スケーリング(可変デッドゾーン)
	float scale = (len - threshold) / (1.0f - threshold);
	dirX = (dirX / len) * scale;
	dirZ = (dirZ / len) * scale;

	// Zは前方向を正に反転
	ret = VNorm(VGet(dirX, 0.0f, -dirZ));

	return ret;
}

VECTOR InputManager::GetDirXZ_RStick(Input::JOYPAD_NO num, float threshold) const
{
	VECTOR ret = {};

	// 指定のコントローラ未割当時、ゼロを返す
	if (GetJoypadNum() <= static_cast<int>(num)) { return ret; }


	auto padInfo = input_->GetJPadInputState(num);

	float dirX = static_cast<float>(padInfo.AKeyRX);
	float dirZ = static_cast<float>(padInfo.AKeyRY);

	// 平方根により、おおよその最大値が1.0となる
	float len = sqrtf((dirX * dirX) + (dirZ * dirZ));
	if (len < threshold)
	{
		return ret;
	}

	// デッドゾーン境界から再スケーリング(可変デッドゾーン)
	float scale = (len - threshold) / (1.0f - threshold);
	dirX = (dirX / len) * scale;
	dirZ = (dirZ / len) * scale;

	// Zは前方向を正に反転
	ret = VNorm(VGet(dirX, 0.0f, -dirZ));

	return ret;
}

void InputManager::RegisterTrigger(const TYPE type, const std::vector<int> keys, const std::vector<Input::JOYPAD_BTN> padButtons, const std::vector<Input::JOYPAD_STICK> padSticks, const Input::MOUSE mouse)
{
	// トリガーの情報を設定
	TriggerInfo info = { keys, padButtons, padSticks, mouse };

	// 情報の格納
	triggerMap_[type] = info;

	// 各種処理の配列
	std::vector<std::function<bool(TYPE, Input::JOYPAD_NO)>> newFuncs;
	std::vector<std::function<bool(TYPE, Input::JOYPAD_NO)>> isTrgDownFuncs;
	std::vector<std::function<bool(TYPE, Input::JOYPAD_NO)>> isTrgUpFuncs;

	// キーが登録されている場合
	if (!info.keys.empty())
	{
		for (auto key : keys)
		{
			input_->Add(key);
		}

		newFuncs.push_back([this](TYPE t, Input::JOYPAD_NO) { return IsNewKey(t); });
		isTrgDownFuncs.push_back([this](TYPE t, Input::JOYPAD_NO) { return IsTrgDownKey(t); });
		isTrgUpFuncs.push_back([this](TYPE t, Input::JOYPAD_NO) { return IsTrgUpKey(t); });

	}
	// パッドのボタンが登録されている場合
	if (!info.padButtons.empty())
	{
		newFuncs.push_back([this](TYPE t, Input::JOYPAD_NO padNo) { return IsNewPadButton(t, padNo); });
		isTrgDownFuncs.push_back([this](TYPE t, Input::JOYPAD_NO padNo) { return IsTrgDownPadButton(t, padNo); });
		isTrgUpFuncs.push_back([this](TYPE t, Input::JOYPAD_NO padNo) { return IsTrgUpPadButton(t, padNo); });
	}
	// パッドのスティックが登録されている場合
	if (!info.padSticks.empty())
	{
		newFuncs.push_back([this](TYPE t, Input::JOYPAD_NO padNo) { return IsNewPadStick(t, padNo); });
		isTrgDownFuncs.push_back([this](TYPE t, Input::JOYPAD_NO padNo) { return IsTrgDownPadStick(t, padNo); });
		isTrgUpFuncs.push_back([this](TYPE t, Input::JOYPAD_NO padNo) { return IsTrgUpPadStick(t, padNo); });
	}
	// マウスの登録がされている場合
	if (info.mouse != Input::MOUSE::MAX)
	{
		newFuncs.push_back([this](TYPE t, Input::JOYPAD_NO padNo) { return IsNewMouse(t); });
		isTrgDownFuncs.push_back([this](TYPE t, Input::JOYPAD_NO padNo) { return IsTrgDownMouse(t); });
		isTrgUpFuncs.push_back([this](TYPE t, Input::JOYPAD_NO padNo) { return IsTrgUpMouse(t); });
	}

	// 処理の登録
	RegisterTriggerFunction(type, newFuncs, isTrgDownFuncs, isTrgUpFuncs);
}

void InputManager::RegisterTriggerFunction(const TYPE type, std::vector<std::function<bool(TYPE, Input::JOYPAD_NO)>> newFuncs, std::vector<std::function<bool(TYPE, Input::JOYPAD_NO)>> trgDownFuncs, std::vector<std::function<bool(TYPE, Input::JOYPAD_NO)>> trgUpFuncs)
{
	funcNewMap_.emplace(type, newFuncs);
	funcTrgDownMap_.emplace(type, trgDownFuncs);
	funcTrgUpMap_.emplace(type, trgUpFuncs);
}


bool InputManager::IsNewKey(const TYPE type)
{
	for (int key : triggerMap_[type].keys)
	{
		if (input_->IsNew(key))
		{
			return true;
		}
	}
	return false;
}
bool InputManager::IsTrgDownKey(const TYPE type)
{
	for (int key : triggerMap_[type].keys)
	{
		if (input_->IsTrgDown(key))
		{
			return true;
		}
	}
	return false;
}
bool InputManager::IsTrgUpKey(const TYPE type)
{
	for (int key : triggerMap_[type].keys)
	{
		if (input_->IsTrgUp(key))
		{
			return true;
		}
	}
	return false;
}


bool InputManager::IsNewPadButton(const TYPE type, const Input::JOYPAD_NO padNo)
{
	for (auto button : triggerMap_[type].padButtons)
	{
		if (input_->IsPadBtnNew(padNo, button))
		{
			return true;
		}
	}
	return false;
}
bool InputManager::IsTrgDownPadButton(const TYPE type, const Input::JOYPAD_NO padNo)
{
	for (auto button : triggerMap_[type].padButtons)
	{
		if (input_->IsPadBtnTrgDown(padNo, button))
		{
			return true;
		}
	}
	return false;
}
bool InputManager::IsTrgUpPadButton(const TYPE type, const Input::JOYPAD_NO padNo)
{
	for (auto button : triggerMap_[type].padButtons)
	{
		if (input_->IsPadBtnTrgUp(padNo, button))
		{
			return true;
		}
	}
	return false;
}


bool InputManager::IsNewPadStick(const TYPE type, const Input::JOYPAD_NO padNo)
{
	for (auto stick : triggerMap_[type].padSticks)
	{
		if (input_->IsStickNew(padNo, stick))
		{
			return true;
		}
	}
	return false;
}
bool InputManager::IsTrgDownPadStick(const TYPE type, const Input::JOYPAD_NO padNo)
{
	for (auto stick : triggerMap_[type].padSticks)
	{
		if (input_->IsStickDown(padNo, stick))
		{
			return true;
		}
	}
	return false;
}
bool InputManager::IsTrgUpPadStick(const TYPE type, const Input::JOYPAD_NO padNo)
{
	for (auto stick : triggerMap_[type].padSticks)
	{
		if (input_->IsStickUp(padNo, stick))
		{
			return true;
		}
	}
	return false;
}


bool InputManager::IsNewMouse(const TYPE type)
{
#ifdef _DEBUG
	if (type != TYPE::DEBUG_CLICK_LEFT && type != TYPE::DEBUG_CLICK_RIGHT
		&& ImGuiWrapper::GetInstance().IsCaptureMouse())
	{
		return false;
	}
#endif
	return input_->IsMouseNew(triggerMap_[type].mouse);
}
bool InputManager::IsTrgDownMouse(const TYPE type)
{
#ifdef _DEBUG
	if (type != TYPE::DEBUG_CLICK_LEFT && type != TYPE::DEBUG_CLICK_RIGHT
		&& ImGuiWrapper::GetInstance().IsCaptureMouse())
	{
		return false;
	}
#endif
	return input_->IsMouseTrgDown(triggerMap_[type].mouse);
}
bool InputManager::IsTrgUpMouse(const TYPE type)
{
#ifdef _DEBUG
	if (type != TYPE::DEBUG_CLICK_LEFT && type != TYPE::DEBUG_CLICK_RIGHT
		&& ImGuiWrapper::GetInstance().IsCaptureMouse())
	{
		return false;
	}
#endif
	return input_->IsMouseTrgUp(triggerMap_[type].mouse);
}