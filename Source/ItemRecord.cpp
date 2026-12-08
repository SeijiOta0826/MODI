#include "ItemRecord.h"

ItemRecord& ItemRecord::GetInstance() {
	static ItemRecord instance;
	return instance;
}

bool ItemRecord::Commit(int _stage, const StageFlags& _picked) {
	if (!IsValidStage(_stage))
		return false;

	auto& record = mRecords[_stage - 1];
	for (int i = 0; i < GameConfig::MAX_ITEMS_PER_STAGE; ++i)
		record[i] = record[i] || _picked[i];	// 前に取ったものは消さない

	const bool isFirstClear = !mCleared[_stage - 1];
	mCleared[_stage - 1] = true;
	return isFirstClear;
}

bool ItemRecord::IsObtained(int _stage, int _slot) const {
	if (!IsValidStage(_stage) || !IsValidSlot(_slot))
		return false;
	return mRecords[_stage - 1][_slot];
}

bool ItemRecord::IsAllObtained(int _stage) const {
	for (int i = 0; i < GameConfig::MAX_ITEMS_PER_STAGE; ++i) {
		if (!IsObtained(_stage, i))
			return false;
	}
	return true;
}

bool ItemRecord::IsCleared(int _stage) const {
	if (!IsValidStage(_stage))
		return false;
	return mCleared[_stage - 1];
}

bool ItemRecord::IsAllDishesUnlocked() const {
	for (int stage = 1; stage <= GameConfig::STAGE_COUNT; ++stage) {
		if (!IsAllObtained(stage))
			return false;
	}
	return true;
}

void ItemRecord::Restore(int _stage, bool _isCleared, const StageFlags& _obtained) {
	if (!IsValidStage(_stage))
		return;
	mCleared[_stage - 1] = _isCleared;
	mRecords[_stage - 1] = _obtained;
}

void ItemRecord::ResetAll() {
	for (auto& record : mRecords)
		record.fill(false);
	mCleared.fill(false);
}

bool ItemRecord::IsValidStage(int _stage) {
	return 1 <= _stage && _stage <= GameConfig::STAGE_COUNT;
}

bool ItemRecord::IsValidSlot(int _slot) {
	return 0 <= _slot && _slot < GameConfig::MAX_ITEMS_PER_STAGE;
}