#include "SaveDataManager.h"

#include "ItemRecord.h"
#include "GameProgress.h"
#include "GameConfig.h"
#include "ScreenConfig.h"

#include <DxLib.h>

#include <charconv>		// std::from_chars
#include <filesystem>
#include <fstream>
#include <string_view>

namespace
{
	constexpr std::string_view KEY_VERSION = "version";
	constexpr std::string_view KEY_TUTORIAL = "tutorial";
	constexpr std::string_view KEY_STAGE_PREFIX = "stage";

	// "12" → 12。数字として読めなければ false
	bool ParseInt(std::string_view _text, int& _out)
	{
		const char* first = _text.data();
		const char* last = _text.data() + _text.size();
		const auto result = std::from_chars(first, last, _out);
		return result.ec == std::errc{} && result.ptr == last;
	}

	// "1,0,1,1" → cleared = true, obtained = {0,1,1}。形式が違えば false
	bool ParseStageValue(std::string_view _value, bool& _isCleared, ItemRecord::StageFlags& _obtained)
	{
		constexpr int FIELD_COUNT = 1 + GameConfig::MAX_ITEMS_PER_STAGE;	// クリア済み + アイテム数
		int fields[FIELD_COUNT]{};

		for (int i = 0; i < FIELD_COUNT; ++i)
		{
			const size_t comma = _value.find(',');
			const std::string_view token = _value.substr(0, comma);

			if (!ParseInt(token, fields[i]))
				return false;

			const bool isLast = (i == FIELD_COUNT - 1);
			if (isLast != (comma == std::string_view::npos))	// 項目数が合わない
				return false;

			if (!isLast)
				_value.remove_prefix(comma + 1);
		}

		_isCleared = (fields[0] != 0);
		for (int slot = 0; slot < GameConfig::MAX_ITEMS_PER_STAGE; ++slot)
			_obtained[slot] = (fields[slot + 1] != 0);
		return true;
	}
}

SaveDataManager& SaveDataManager::GetInstance()
{
	static SaveDataManager instance;
	return instance;
}

bool SaveDataManager::Load()
{
	EnsureDirectories();

	std::ifstream file(SAVE_FILE);
	if (!file)
		return false;	// 初回起動 : 新規データとして始める

	std::string line;
	while (std::getline(file, line))
	{
		if (!line.empty() && line.back() == '\r')	// 改行コードの違いを吸収
			line.pop_back();
		if (line.empty() || line[0] == '#')			// 空行・コメントは飛ばす
			continue;

		const size_t equal = line.find('=');
		if (equal == std::string::npos)
			continue;

		const std::string_view key = std::string_view(line).substr(0, equal);
		const std::string_view value = std::string_view(line).substr(equal + 1);

		if (key == KEY_VERSION)
		{
			// 現状は version=1 のみ。形式を変えたらここで古いデータを変換する
			continue;
		}

		if (key == KEY_TUTORIAL)
		{
			GameProgress::SetTutorialCleared(value == "1");
			continue;
		}

		if (key.starts_with(KEY_STAGE_PREFIX))
		{
			int stage = 0;
			if (!ParseInt(key.substr(KEY_STAGE_PREFIX.size()), stage))
				continue;
			if (stage < 1 || stage > GameConfig::STAGE_COUNT)
				continue;

			bool isCleared = false;
			ItemRecord::StageFlags obtained{};
			if (ParseStageValue(value, isCleared, obtained))
				ItemRecord::GetInstance().Restore(stage, isCleared, obtained);
		}
	}
	return true;
}

bool SaveDataManager::Save()
{
	EnsureDirectories();

	// -- 一時ファイルへ書き出す -- //
	{
		std::ofstream file(TEMP_FILE, std::ios::trunc);
		if (!file)
			return false;

		const ItemRecord& record = ItemRecord::GetInstance();

		file << KEY_VERSION << '=' << SAVE_VERSION << '\n';
		file << KEY_TUTORIAL << '=' << (GameProgress::IsTutorialCleared() ? 1 : 0) << '\n';
		file << "# stageN=cleared,item0,item1,item2\n";

		for (int stage = 1; stage <= GameConfig::STAGE_COUNT; ++stage)
		{
			file << KEY_STAGE_PREFIX << stage << '=' << (record.IsCleared(stage) ? 1 : 0);
			for (int slot = 0; slot < GameConfig::MAX_ITEMS_PER_STAGE; ++slot)
				file << ',' << (record.IsObtained(stage, slot) ? 1 : 0);
			file << '\n';
		}

		file.flush();
		if (!file)
			return false;
	}	// ここでファイルが閉じられる

	// -- 書き終わってから本番ファイルと置き換える(途中で落ちても古い save.txt が残る) -- //
	std::error_code error;
	std::filesystem::rename(TEMP_FILE, SAVE_FILE, error);
	return !error;
}

bool SaveDataManager::DeleteAll()
{
	// -- メモリ上の記録を初期状態へ -- //
	ItemRecord::GetInstance().ResetAll();
	GameProgress::SetTutorialCleared(false);

	// -- ファイル(save.txt・スクリーンショット)をフォルダごと削除 -- //
	std::error_code error;
	std::filesystem::remove_all(SAVE_DIR, error);
	return !error;
}

bool SaveDataManager::SaveScreenshot(int _stage)
{
	if (_stage < 1 || _stage > GameConfig::STAGE_COUNT)
		return false;

	EnsureDirectories();

	const std::string path = GetScreenshotPath(_stage);
	const int result = SaveDrawScreenToPNG(
		0, 0,
		static_cast<int>(ScreenConfig::SCREEN_WIDTH),
		static_cast<int>(ScreenConfig::SCREEN_HEIGHT),
		path.c_str()
	);
	return result == 0;
}

std::string SaveDataManager::GetScreenshotPath(int _stage) const
{
	return std::string(SCREENSHOT_DIR) + "/Stage" + std::to_string(_stage) + ".png";
}

bool SaveDataManager::HasScreenshot(int _stage) const
{
	std::error_code error;
	return std::filesystem::exists(GetScreenshotPath(_stage), error);
}

void SaveDataManager::EnsureDirectories() const
{
	std::error_code error;	// 失敗しても例外を投げさせない(保存できないだけでゲームは続ける)
	std::filesystem::create_directories(SCREENSHOT_DIR, error);	// SaveData も一緒に作られる
}
