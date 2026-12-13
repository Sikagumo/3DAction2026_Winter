#pragma once
#include <memory>
#include "SceneBase.h"
#include "../Object/Common/Transform.h"

class TitleSwordAura;

class TitleScene : public SceneBase
{

public:

	TitleScene(void);

	~TitleScene(void)override;

	void Load(void) override;
	void Initialize(void) override;
	void Update(void) override;
	void Draw(void) override;


private:

	// タイトル背景に配置するプレイヤーの剣
	Transform swordTransform_;
	std::unique_ptr<TitleSwordAura> swordAura_ = nullptr;

	// タイトル背景のステージ
	Transform stage_;

	// 剣の調整用パラメータ
	VECTOR swordPos_ = {};
	VECTOR swordRot_ = {};
	float swordScale_ = 1.0f;

	// ステージの調整用パラメータ
	VECTOR stagePos_ = {};
	VECTOR stageRot_ = {};
	float stageScale_ = 1.0f;

#ifdef _DEBUG
	// ImGuiで剣とステージの値を調整する
	void DrawImGui(void);
#endif
};
