#pragma once
#include <string>
#include <vector>

class Resource
{
public:

	enum class LOAD_TYPE
	{
		NONE = -1,

		IMAGE,         // 単一画像
		IMAGES,        // 複数画像
		MODEL,         // 3Dモデル
		MOVIE,         // 映像ファイル
		ANIMATION,     // アニメーションファイル
		EFFECT,        // エフェクト
		SOUND,         // 音声
		SOUND_3D,      // 3D音声
		VERTEX_SHADER, // 頂点シェーダ
		PIXEL_SHADER,  // ピクセルシェーダ
	};


	Resource(void);

	/// @brief コンストラクタ
	/// @param loadType 読み込むファイルの種類
	/// @param path ファイルパス
	Resource(LOAD_TYPE loadType, const std::string& path);

	/// @brief 複数画像時のコンストラクタ
	/// @param loadType 読み込むファイルの種類
	/// @param path ファイルパス
	/// @param allNum 画像数
	/// @param numX 横画像数
	/// @param numY 縦画像数
	Resource(LOAD_TYPE type, const std::string& path
			 , int allNum, int numX, int numY);

	~Resource(void) = default;


	void Load(void);
	void Release(void);

	/// @brief ハンドルコピー処理
	/// @param images 画像ハンドル
	void CopyHandle(int* images);

	/// @brief 重複させる3DモデルID割り当て処理
	void SetDuplicateModelId(int id);

	/// @brief リソースのIDを取得
	int LoadHandleId(void)const { return handleId_; };

	/// @brief 複数画像の個別取得
	/// @param 取得する画像番号
	int GetHandleImagesId(int imageNum)const;

	/// @brief リソースのハンドルパスを取得 
	std::string GetHandlePath(void)const { return path_; };

	/// @brief 読み込むファイルの対象の種類の取得処理 
	LOAD_TYPE GetLoadType(void)const { return resType_; };

	/// @brief 非同期ロード中か判定する
	bool IsAsyncLoading(void) const;


private:

	// 複数画像の枚数
	const int allNum_;

	// 複数画像の軸別の最大画像数
	const int numX_;
	const int numY_;

	// 複数画像のハンドルID
	std::vector<int> handleIds_;

	// 読み込むファイルの種類
	LOAD_TYPE resType_;

	// 読み込み先
	std::string path_;
	
	// 単一読み込みハンドルID
	int handleId_;

	// モデル複製用リスト
	std::vector<int> duplicationModelIds_;


	/// @brief 読み込み処理
	void LoadImageAndMovie(void);
	void LoadImages(void);
	void LoadModelAndAnimation(void);
	void LoadEffect(void);
	void LoadSound(void);
	void LoadShaderVertex(void);
	void LoadShaderPixel(void);

	/// @brief リソース解放処理
	void ReleaseImageAndMovie(void)const;
	void ReleaseImages(void);
	void ReleaseModelAndAnimation(void)const;
	void ReleaseEffect(void)const;
	void ReleaseSound(void)const;
	void ReleaseShaderVertex(void)const;
	void ReleaseShaderPixel(void)const;
};