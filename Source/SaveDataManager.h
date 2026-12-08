#pragma once
#include <string>

/* memo :
* セーブデータ(SaveData/save.txt と 初クリア時のスクリーンショット)の読み書きを担当するクラス
* 記録そのものは ItemRecord / GameProgress が持ち、このクラスはファイルとの受け渡しだけを行う
*/
class SaveDataManager
{
public:
	static SaveDataManager& GetInstance();

	bool Load();	// save.txt → ItemRecord / GameProgress へ反映する(ファイルが無ければ何もせず false)
	bool Save();	// ItemRecord / GameProgress → save.txt へ書き出す

	// SaveData フォルダごと削除し、メモリ上の記録も初期状態に戻す(デバッグ用)
	bool DeleteAll();

	// -- 初クリア時のスクリーンショット -- //
	bool SaveScreenshot(int _stage);					// 描画中の裏画面をPNGで保存する(Scene::Draw の直後に呼ぶ)
	std::string GetScreenshotPath(int _stage) const;	// 例 : "SaveData/Screenshot/Stage1.png"
	bool HasScreenshot(int _stage) const;				// 画像ファイルが存在するか(ThanksStage用)

private:
	SaveDataManager() = default;
	SaveDataManager(const SaveDataManager&) = delete;
	SaveDataManager& operator=(const SaveDataManager&) = delete;

	void EnsureDirectories() const;		// 保存先フォルダが無ければ作る

	static constexpr const char* SAVE_DIR = "SaveData";
	static constexpr const char* SAVE_FILE = "SaveData/save.txt";
	static constexpr const char* TEMP_FILE = "SaveData/save.tmp";	// 書き込み途中の一時ファイル
	static constexpr const char* SCREENSHOT_DIR = "SaveData/Screenshot";
	static constexpr int SAVE_VERSION = 1;		// 保存形式を変えたら増やす
};
