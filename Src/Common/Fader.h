#pragma once

class Fader
{

public:

	// フェードが進む速さ
	static constexpr float SPEED_ALPHA = 8.5f;

	// 状態
	enum class STATE
	{
		NONE, 
		FADE_OUT,	// 徐々に暗転
		FADE_IN		// 徐々に明転
	};

	Fader(void);
	~Fader(void) = default;

	// 状態の取得
	STATE GetState(void) const { return state_;  };

	// フェード処理が終了しているか
	bool IsEnd(void) const { return isEnd_; };

	// 指定フェードを開始する
	void SetFade(STATE state);

	void Update(void);
	void Draw(void);


private:

	// 状態
	STATE state_ = STATE::NONE;

	// 透明度
	float alpha_ = 0.0f;

	// 状態(STATE)を保ったまま終了判定を行うため、
	// Update->Draw->Updateの1フレーム判定用
	bool isPreEnd_ = true;

	// フェード処理の終了判定
	bool isEnd_ = true;

};
