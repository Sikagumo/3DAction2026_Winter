#pragma once
#include <Windows.h>
#include <memory>

class UILayoutController;

class ImGuiWrapper
{
public:

	/// @brief インスタンスの生成
	static void CreateInstance(void);

	/// @brief インスタンスの取得
	static ImGuiWrapper& GetInstance(void);

	void Initialize(void);
	void Update(void);
	void Draw(void);
	void DestroyInstance(void);

	/// @brief UI配置コントローラの取得
	/// @details パネルの登録は Add、描画処理が参照するオブジェクトの破棄前に Unbind を呼ぶこと
	UILayoutController& GetLayout(void) { return *layout_; }

	/// @brief ImGuiがマウスを使用中か(ImGuiウィンドウ上にカーソルがある、操作中など)
	/// @details trueの間は、ゲーム側のマウス入力を無視すること
	bool IsCaptureMouse(void)const;


private:

	// 静的インスタンス
	static ImGuiWrapper* instance_;

	// UI配置コントローラ
	std::unique_ptr<UILayoutController> layout_;

	// ウインドウプロージャ
    static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

	// デフォルトコンストラクタをprivateにして、
	// 外部から生成できない様にする
	ImGuiWrapper(void);

	// コピーコンストラクタも同様
	ImGuiWrapper(const ImGuiWrapper&);

	// デストラクタも同様
	~ImGuiWrapper(void);

	void UpdateInputMouse(void);
	void UpdateNewFrame(void);

};

