#include "../Manager/InputManager.h"
#include "../Manager/SceneManager.h"
#include "../../Lib/ImGui/backends/imgui_impl_dx11.h"
#include "../../Lib/ImGui/backends/imgui_impl_win32.h"
#include "UILayoutController.h"
#include <DxLib.h>
#include "ImGuiWrapper.h"

ImGuiWrapper* ImGuiWrapper::instance_ = nullptr;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

void ImGuiWrapper::CreateInstance(void)
{
	if (instance_ == nullptr)
	{
		instance_ = new ImGuiWrapper();
	}
	instance_->Initialize();
}

ImGuiWrapper& ImGuiWrapper::GetInstance(void)
{
	return *instance_;
}

ImGuiWrapper::ImGuiWrapper(void)
{
}

ImGuiWrapper::~ImGuiWrapper(void)
{
}

bool ImGuiWrapper::IsCaptureMouse(void) const
{
	return ImGui::GetIO().WantCaptureMouse;
}

void ImGuiWrapper::Initialize(void)
{
	// ウインドウへのメッセージ(イベント)を
	// フックするウインドウプロージャを登録する
	DxLib::SetHookWinProc(WndProc);
	
	// ImGuiの初期化
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	
	ImGui_ImplWin32_Init(DxLib::GetMainWindowHandle());
	ImGui_ImplDX11_Init(
		(ID3D11Device*)DxLib::GetUseDirect3D11Device(),
		(ID3D11DeviceContext*)DxLib::GetUseDirect3D11DeviceContext());

	// UI配置コントローラ
	layout_ = std::make_unique<UILayoutController>();
	layout_->Load();
}

void ImGuiWrapper::Update(void)
{
	// マウス入力制御
	UpdateInputMouse();

	// ImGui更新準備
  	UpdateNewFrame();
}

void ImGuiWrapper::Draw(void)
{
#ifdef _DEBUG
	// デバッグモード中のみ、レイアウト編集(エディタ・ドラッグ)を許可する
	layout_->SetEditable(SceneManager::GetInstance().GetIsDebugMode());
#endif

	// UI配置コントローラの描画
	layout_->Draw();

	// ImGui描画
	ImGui::Render();
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

	// 他の描画処理から、DxLib描画に戻る時に必要な処理
	DxLib::RefreshDxLibDirect3DSetting();
}

void ImGuiWrapper::DestroyInstance(void)
{
	// 登録済みパネルの描画処理を破棄
	layout_.reset();

	// ImGuiの解放
	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();

	delete instance_;
}

LRESULT ImGuiWrapper::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	const UINT SYSTEM_COMMAND_MASK = 0xfff0;

	// このウインドウプロージャの戻り値を使用しない
	DxLib::SetUseHookWinProcReturnValue(false);

	// ImGuiにウィンドウイベントを渡す
	if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
	{
		return true;
	}

	switch (msg)
	{
		case WM_SIZE:
		{
			if (wParam == SIZE_MINIMIZED)
				return 0;
			return 0;
		}
		case WM_SYSCOMMAND:
		{
			if ((wParam & SYSTEM_COMMAND_MASK) == SC_KEYMENU) // Disable ALT application menu
			return 0;
		}
		break;

		case WM_DESTROY:
		{
			::PostQuitMessage(0);
			return 0;
		}
	}

	return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}

void ImGuiWrapper::UpdateInputMouse(void)
{
	// マウス情報をImGuiに渡す(InputManager使用)
	ImGuiIO& io = ImGui::GetIO();

	auto& input = InputManager::GetInstance();
	auto mousePos = input.GetMousePos();
	io.AddMousePosEvent(static_cast<float>(mousePos.x), static_cast<float>(mousePos.y));
	io.AddMouseButtonEvent(ImGuiMouseButton_Left, input.IsTrgDown(InputManager::TYPE::DEBUG_CLICK_LEFT));
	io.AddMouseButtonEvent(ImGuiMouseButton_Right, input.IsTrgDown(InputManager::TYPE::DEBUG_CLICK_RIGHT));
}

void ImGuiWrapper::UpdateNewFrame(void)
{
	// ImGui操作前準備
	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
}