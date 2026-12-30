/**
@author		Shun Moriya
@copyright	2024- Shun Moriya
All Rights Reserved.

https://www.youtube.com/channel/UCkLXe57GpUyaOoj2ycREU1Q
*/

#include "DrawLots.h"
#include "DrawLotsRandom.h"
#include "BuildInformation.h"
#include "PluginInformation.h"
#include <GenericPlatform/GenericPlatformMath.h>

namespace DrawLotsPrivate
{
	// Rand() supplies at least 15 bits on supported platforms. Rejection sampling
	// avoids modulo bias and supports totals larger than RAND_MAX.
	uint64 RandomBelow(uint64 bound, FRandomStream* stream)
	{
		const uint64 threshold = (uint64(0) - bound) % bound;
		uint64 random;
		do
		{
			if (stream && bound <= MAX_uint32)
			{
				const uint32 b = uint32(bound);
				uint32 value;
				const uint64 bucket = (uint64(1) << 32) / b;
				do { value = stream->GetUnsignedInt(); } while (uint64(value) >= bucket * b);
				return uint64(value) / bucket;
			}
			random = 0;
			for (int32 i = 0; i < 5; ++i)
				random = (random << 15) | (uint64(stream ? stream->GetUnsignedInt() >> 17 : FGenericPlatformMath::Rand()) & 0x7fff);
		} while (random < threshold);
		return random % bound;
	}

	template<typename Weight>
	int32 DrawIndex(int32 count, Weight weight, int32 excluded, FRandomStream* stream = nullptr)
	{
		uint64 total = 0;
		for (int32 i = 0; i < count; ++i)
			if (i != excluded)
				total += weight(i);
		if (total == 0)
			return INDEX_NONE;

		uint64 ticket = RandomBelow(total, stream);
		for (int32 i = 0; i < count; ++i)
		{
			if (i == excluded)
				continue;
			const uint64 odds = weight(i);
			if (ticket < odds)
				return i;
			ticket -= odds;
		}
		return INDEX_NONE;
	}
}

UObject* FDrawLotsObject::Draw(const bool consecutive) const
{
	const int32 result = DrawLotsPrivate::DrawIndex(LotteryItems.Num(),
		[this](int32 i) { return LotteryItems[i].Odds; },
		consecutive ? INDEX_NONE : mLastLotteryNumber);
	if (result == INDEX_NONE)
		return nullptr;
	mLastLotteryNumber = result;
	return LotteryItems[result].Item;
}

int32 FDrawLotsIndex::Draw(const bool consecutive) const
{
	const int32 result = DrawLotsPrivate::DrawIndex(Odds.Num(),
		[this](int32 i) { return Odds[i]; },
		consecutive ? INDEX_NONE : mLastLotteryNumber);
	if (result != INDEX_NONE)
		mLastLotteryNumber = result;
	return result;
}

UObject* FDrawLotsObject::DrawFromStream(FRandomStream& stream, bool consecutive) const
{
	const int32 result = DrawLotsPrivate::DrawIndex(LotteryItems.Num(),
		[this](int32 i) { return LotteryItems[i].Odds; },
		consecutive ? INDEX_NONE : mLastLotteryNumber, &stream);
	if (result == INDEX_NONE)
		return nullptr;
	mLastLotteryNumber = result;
	return LotteryItems[result].Item;
}

int32 FDrawLotsIndex::DrawFromStream(FRandomStream& stream, bool consecutive) const
{
	const int32 result = DrawLotsPrivate::DrawIndex(Odds.Num(), [this](int32 i) { return Odds[i]; },
		consecutive ? INDEX_NONE : mLastLotteryNumber, &stream);
	if (result != INDEX_NONE)
		mLastLotteryNumber = result;
	return result;
}
