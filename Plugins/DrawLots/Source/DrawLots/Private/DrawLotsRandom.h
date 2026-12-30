#pragma once
#include "CoreMinimal.h"
#include "Math/RandomStream.h"

namespace DrawLotsPrivate
{
	uint64 RandomBelow(uint64 Bound, FRandomStream* Stream);
}
