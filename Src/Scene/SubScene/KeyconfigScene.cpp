#include "KeyConfigScene.h"
#include <DxLib.h>
#include "../../Application.h"
#include "../../Manager/SceneManager.h"
#include "../../Manager/InputManager.h"

namespace
{
	constexpr int EXPAND_INTERVAL = 20;
	constexpr int MARGIN_SIZE = 80;
}

KeyConfigScene::KeyConfigScene(void)
	: SceneBase()
{
}

void KeyConfigScene::Load(void)
{
}

void KeyConfigScene::Initialize(void)
{
	frame_ = 0;
	selectedIndex_ = 0;
	update_ = &KeyConfigScene::AppearUpdate;
	draw_ = &KeyConfigScene::ExpandDraw;

	InitKeyBoardNames();
	InitPadNames();
	LoadTempConfig();

	keyConfMenus_ = { "保存して閉じる", "保存せず閉じる", "デフォルトに戻す" };

	keyConfExecTable_["保存して閉じる"] = [this](void)
		{
			ApplyConfig();
			update_ = &KeyConfigScene::DisappearUpdate;
			draw_ = &KeyConfigScene::ExpandDraw;
		};

	keyConfExecTable_["保存せず閉じる"] = [this](void)
		{
			update_ = &KeyConfigScene::DisappearUpdate;
			draw_ = &KeyConfigScene::ExpandDraw;
		};

	keyConfExecTable_["デフォルトに戻す"] = [this](void)
		{
			// 初期設定に戻して一時データへ再読み込み
			InputManager::GetInstance().Initialize();
			LoadTempConfig();
		};
}

void KeyConfigScene::Update(void)
{
	(this->*update_)();
}

void KeyConfigScene::Draw(void)
{
	(this->*draw_)();
}

void KeyConfigScene::InitKeyBoardNames(void)
{
	keyBoardNameTable_[KEY_INPUT_BACK] = "BSキー";
	keyBoardNameTable_[KEY_INPUT_TAB] = "Tabキー";
	keyBoardNameTable_[KEY_INPUT_RETURN] = "Enterキー";
	keyBoardNameTable_[KEY_INPUT_ESCAPE] = "ESCキー";
	keyBoardNameTable_[KEY_INPUT_SPACE] = "Spaceキー";
	keyBoardNameTable_[KEY_INPUT_LSHIFT] = "左Shiftキー";
	keyBoardNameTable_[KEY_INPUT_RSHIFT] = "右Shiftキー";
	keyBoardNameTable_[KEY_INPUT_A] = "Aキー";
	keyBoardNameTable_[KEY_INPUT_B] = "Bキー";
	keyBoardNameTable_[KEY_INPUT_C] = "Cキー";
	keyBoardNameTable_[KEY_INPUT_D] = "Dキー";
	keyBoardNameTable_[KEY_INPUT_E] = "Eキー";
	keyBoardNameTable_[KEY_INPUT_F] = "Fキー";
	keyBoardNameTable_[KEY_INPUT_G] = "Gキー";
	keyBoardNameTable_[KEY_INPUT_H] = "Hキー";
	keyBoardNameTable_[KEY_INPUT_I] = "Iキー";
	keyBoardNameTable_[KEY_INPUT_J] = "Jキー";
	keyBoardNameTable_[KEY_INPUT_K] = "Kキー";
	keyBoardNameTable_[KEY_INPUT_L] = "Lキー";
	keyBoardNameTable_[KEY_INPUT_M] = "Mキー";
	keyBoardNameTable_[KEY_INPUT_N] = "Nキー";
	keyBoardNameTable_[KEY_INPUT_O] = "Oキー";
	keyBoardNameTable_[KEY_INPUT_P] = "Pキー";
	keyBoardNameTable_[KEY_INPUT_Q] = "Qキー";
	keyBoardNameTable_[KEY_INPUT_R] = "Rキー";
	keyBoardNameTable_[KEY_INPUT_S] = "Sキー";
	keyBoardNameTable_[KEY_INPUT_T] = "Tキー";
	keyBoardNameTable_[KEY_INPUT_U] = "Uキー";
	keyBoardNameTable_[KEY_INPUT_V] = "Vキー";
	keyBoardNameTable_[KEY_INPUT_W] = "Wキー";
	keyBoardNameTable_[KEY_INPUT_X] = "Xキー";
	keyBoardNameTable_[KEY_INPUT_Y] = "Yキー";
	keyBoardNameTable_[KEY_INPUT_Z] = "Zキー";
	keyBoardNameTable_[KEY_INPUT_0] = "0キー";
	keyBoardNameTable_[KEY_INPUT_1] = "1キー";
	keyBoardNameTable_[KEY_INPUT_2] = "2キー";
	keyBoardNameTable_[KEY_INPUT_3] = "3キー";
	keyBoardNameTable_[KEY_INPUT_4] = "4キー";
	keyBoardNameTable_[KEY_INPUT_5] = "5キー";
	keyBoardNameTable_[KEY_INPUT_6] = "6キー";
	keyBoardNameTable_[KEY_INPUT_7] = "7キー";
	keyBoardNameTable_[KEY_INPUT_8] = "8キー";
	keyBoardNameTable_[KEY_INPUT_9] = "9キー";
}

void KeyConfigScene::InitPadNames(void)
{
	padInputNameTable_[PAD_INPUT_A] = "Aボタン";
	padInputNameTable_[PAD_INPUT_B] = "Bボタン";
	padInputNameTable_[PAD_INPUT_C] = "Xボタン";
	padInputNameTable_[PAD_INPUT_X] = "Yボタン";
	padInputNameTable_[PAD_INPUT_Y] = "左ショルダー";
	padInputNameTable_[PAD_INPUT_Z] = "右ショルダー";
	padInputNameTable_[PAD_INPUT_L] = "SELECTボタン";
	padInputNameTable_[PAD_INPUT_R] = "STARTボタン";
	padInputNameTable_[PAD_INPUT_START] = "左スティック押し込み";
	padInputNameTable_[PAD_INPUT_M] = "右スティック押し込み";
}

void KeyConfigScene::LoadTempConfig(void)
{
	// 現在の InputManager::Initialize の登録内容に合わせた表示用リスト
	// ※InputManager側から取得できるようにした場合はそちらからコピーしてください
	configItems_ =
	{
		{ InputManager::TYPE::PLAYER_ATTACK_LIGHT, "弱攻撃",   -1,               PAD_INPUT_C },
		{ InputManager::TYPE::PLAYER_ATTACK_HEAVY, "強攻撃",   KEY_INPUT_R,      PAD_INPUT_B },
		{ InputManager::TYPE::PLAYER_DASH,         "ダッシュ", KEY_INPUT_LSHIFT, PAD_INPUT_START },
		{ InputManager::TYPE::PLAYER_DEFENSE,      "防御",     -1,               PAD_INPUT_A },
		{ InputManager::TYPE::PLAYER_DODGE,        "回避",     KEY_INPUT_SPACE,  PAD_INPUT_B },
		{ InputManager::TYPE::PLAYER_RECOVERY,     "回復",     KEY_INPUT_E,      0 },
	};
}

void KeyConfigScene::ApplyConfig(void)
{
	// TODO: InputManager にキー割り当てを書き換えるメソッドを用意してここで反映する
}

void KeyConfigScene::AppearUpdate(void)
{
	if (++frame_ >= EXPAND_INTERVAL)
	{
		update_ = &KeyConfigScene::NormalUpdate;
		draw_ = &KeyConfigScene::NormalDraw;
	}
}

void KeyConfigScene::IntermediateUpdate(void)
{
	GetHitKeyStateAll(lastKeyState_.data());
	lastPadState_ = GetJoypadInputState(DX_INPUT_PAD1);
	update_ = &KeyConfigScene::EditingUpdate;
	draw_ = &KeyConfigScene::EditingDraw;
}

void KeyConfigScene::NormalUpdate(void)
{
	auto& input = InputManager::GetInstance();

	if (input.IsTrgDown(InputManager::TYPE::SELECT_CANCEL)
		|| input.IsTrgDown(InputManager::TYPE::PAUSE))
	{
		update_ = &KeyConfigScene::DisappearUpdate;
		draw_ = &KeyConfigScene::ExpandDraw;
		return;
	}

	const int configCount = static_cast<int>(configItems_.size());

	if (input.IsTrgDown(InputManager::TYPE::SELECT_DECISION))
	{
		if (selectedIndex_ < configCount)
		{
			update_ = &KeyConfigScene::IntermediateUpdate;
			return;
		}
		else
		{
			const int menuIndex = selectedIndex_ - configCount;
			const std::string& menuName = keyConfMenus_[menuIndex];
			keyConfExecTable_[menuName]();
			return;
		}
	}

	const int rowsNum = configCount + static_cast<int>(keyConfMenus_.size());

	if (input.IsTrgDown(InputManager::TYPE::SELECT_UP))
	{
		selectedIndex_ = (selectedIndex_ + rowsNum - 1) % rowsNum;
	}
	if (input.IsTrgDown(InputManager::TYPE::SELECT_DOWN))
	{
		selectedIndex_ = (selectedIndex_ + 1) % rowsNum;
	}
}

void KeyConfigScene::EditingUpdate(void)
{
	if (InputManager::GetInstance().IsTrgDown(InputManager::TYPE::SELECT_DECISION))
	{
		update_ = &KeyConfigScene::NormalUpdate;
		draw_ = &KeyConfigScene::NormalDraw;
		return;
	}

	std::array<char, 256> keyState{};
	GetHitKeyStateAll(keyState.data());
	const int padState = GetJoypadInputState(DX_INPUT_PAD1);

	ConfigItem& item = configItems_[selectedIndex_];

	// キーボード入力チェック
	for (int i = 0; i < static_cast<int>(keyState.size()); ++i)
	{
		if (keyState[i] && !lastKeyState_[i])
		{
			if (keyBoardNameTable_.contains(i))
			{
				item.keyCode = i;
			}
			break;
		}
	}

	// パッド入力チェック
	int bit = 1;
	for (int i = 0; i < 32; ++i)
	{
		if ((padState & bit) && !(lastPadState_ & bit))
		{
			if (padInputNameTable_.contains(bit))
			{
				item.padBit = bit;
			}
			break;
		}
		bit <<= 1;
	}

	lastKeyState_ = keyState;
	lastPadState_ = padState;
}

void KeyConfigScene::DisappearUpdate(void)
{
	if (--frame_ <= 0)
	{
		SceneManager::GetInstance().PopScene();
		return;
	}
}

void KeyConfigScene::ExpandDraw(void)
{
	DrawFrame(static_cast<float>(frame_) / static_cast<float>(EXPAND_INTERVAL));
}

void KeyConfigScene::NormalDraw(void)
{
	DrawFrame(1.0f);
	DrawRows(false);
}

void KeyConfigScene::EditingDraw(void)
{
	DrawFrame(1.0f);
	DrawRows(true);
}

void KeyConfigScene::DrawRows(bool isEditing)
{
	constexpr int TEXT_TOP = MARGIN_SIZE + 50;
	constexpr int TEXT_LEFT = MARGIN_SIZE + 100;
	constexpr int ROW_HEIGHT = 30;

	int y = TEXT_TOP;
	const int configCount = static_cast<int>(configItems_.size());

	for (int i = 0; i < configCount; ++i)
	{
		unsigned int rowCol = 0xffffff;
		int x = TEXT_LEFT;

		if (selectedIndex_ == i)
		{
			DrawString(x - 30, y, "⇒", 0xff0000);
			rowCol = 0xffccff;
			x += 10;

			if (isEditing)
			{
				rowCol = 0xaa0088;
				x += 20;
			}
		}

		const ConfigItem& item = configItems_[i];
		DrawFormatString(x, y, rowCol, "%s", item.label.c_str());

		x += 140;
		const std::string keyName = keyBoardNameTable_.contains(item.keyCode) ? keyBoardNameTable_[item.keyCode] : "なし";
		DrawFormatString(x, y, rowCol, "keybd : %s", keyName.c_str());

		x += 190;
		const std::string padName = padInputNameTable_.contains(item.padBit) ? padInputNameTable_[item.padBit] : "なし";
		DrawFormatString(x, y, rowCol, "pad : %s", padName.c_str());

		y += ROW_HEIGHT;
	}

	y += ROW_HEIGHT * 2;

	const int menuCount = static_cast<int>(keyConfMenus_.size());
	for (int i = 0; i < menuCount; ++i)
	{
		int x = TEXT_LEFT + 200;
		unsigned int rowCol = 0xffffff;

		if (selectedIndex_ == configCount + i)
		{
			DrawString(x - 30, y, "⇒", 0xff0000);
			rowCol = 0xffccff;
			x += 10;
		}
		DrawFormatString(x, y, rowCol, "%s", keyConfMenus_[i].c_str());

		y += ROW_HEIGHT;
	}
}

void KeyConfigScene::DrawFrame(float rate)
{
	const float height = static_cast<float>(Application::SCREEN_SIZE_Y - MARGIN_SIZE) / 2.0f;
	const float left = static_cast<float>(MARGIN_SIZE);
	const float right = static_cast<float>(Application::SCREEN_SIZE_X - MARGIN_SIZE);
	const float top = static_cast<float>(Application::SCREEN_HALF_Y) - height * rate;
	const float bottom = static_cast<float>(Application::SCREEN_HALF_Y) + height * rate;

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 128);
	DrawBoxAA(left, top, right, bottom, 0x00aa00, TRUE, 1.0f);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	DrawBoxAA(left, top, right, bottom, 0xffffff, FALSE, 3.0f);
}