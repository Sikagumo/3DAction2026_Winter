#pragma once
#include <Windows.h>

class ImGuiWrapper
{
public:

	// インスタンスの生成
	static void CreateInstance(void);

	// インスタンスの取得
	static ImGuiWrapper& GetInstance(void);

	// 初期化・更新・描画・破棄
	void Initialize(void);
	void Update(void);
	void Draw(void);
	void DestroyInstance(void);

	// ImGuiがマウスを使っているか
	bool IsCaptureMouse(void) const;


private:

	// 静的インスタンス
	static ImGuiWrapper* instance_;

	// ウインドウプロージャ
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

	// 外部からの生成・コピーを禁止
	ImGuiWrapper(void);
	ImGuiWrapper(const ImGuiWrapper&);
	~ImGuiWrapper(void);

	void UpdateInputMouse(void);
	void UpdateNewFrame(void);
};

