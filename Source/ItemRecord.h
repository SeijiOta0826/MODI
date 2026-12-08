#pragma once
#include <array>
#include "GameConfig.h"

// クリア時に確定した取得記録（シーンをまたいで残る）
class ItemRecord {
public:
	using StageFlags = std::array<bool, GameConfig::MAX_ITEMS_PER_STAGE>;

	static ItemRecord& GetInstance();

	bool Commit(int _stage, const StageFlags& _picked);	// クリア時に呼ぶ。初クリアなら true を返す
	bool IsObtained(int _stage, int _slot) const;
	bool IsAllObtained(int _stage) const;				// 3つ全部取得済みか
	bool IsCleared(int _stage) const;					// 1度でもゴールしたか
	bool IsAllDishesUnlocked() const;					// 全ステージの料理が完成したか(ThanksStage の突入条件)

	// セーブデータ読込専用 : 記録をそのまま上書きする(SaveDataManager::Load から呼ぶ)
	void Restore(int _stage, bool _isCleared, const StageFlags& _obtained);

	// すべての記録を消す(デバッグ用のセーブデータ削除から呼ぶ)
	void ResetAll();

private:
	ItemRecord() = default;
	ItemRecord(const ItemRecord&) = delete;
	ItemRecord& operator=(const ItemRecord&) = delete;

	static bool IsValidStage(int _stage);
	static bool IsValidSlot(int _slot);

	std::array<StageFlags, GameConfig::STAGE_COUNT> mRecords{};
	std::array<bool, GameConfig::STAGE_COUNT> mCleared{};		// クリア済みフラグ
};