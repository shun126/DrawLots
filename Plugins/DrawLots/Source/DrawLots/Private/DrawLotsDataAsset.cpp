#include "DrawLotsDataAsset.h"

bool UDrawLotsDataAsset::DrawHierarchy(FDrawLotsHierarchyState& State, FRandomStream& Stream,
	const TMap<FName, float>& WeightMultipliers, FDrawLotsHierarchyResult& Result) const
{
	Result = FDrawLotsHierarchyResult();
	if (State.Root.Get() != this)
	{
		State.Reset();
		State.Root = const_cast<UDrawLotsDataAsset*>(this);
	}
	const UDrawLotsDataAsset* Current = this;
	TSet<const UDrawLotsDataAsset*> Active;
	FString Path = GetPathName();
	for (int32 Depth = 0; Depth < 32; ++Depth)
	{
		if (Active.Contains(Current))
		{
			Result.Failure = TEXT("Cycle in child lottery tables.");
			return false;
		}
		Active.Add(Current);
		FDrawLotsState& NodeState = State.States.FindOrAdd(Path);
		FDrawLotsTrace Trace;
		const int32 Index = UDrawLotsTableLibrary::DrawTableDetailed(Current->Table, NodeState, Stream, WeightMultipliers, Trace);
		Trace.TablePath = Path;
		Result.Steps.Add(MoveTemp(Trace));
		if (!Current->Table.Entries.IsValidIndex(Index))
		{
			Result.Failure = TEXT("No eligible entry in ") + Path;
			return false;
		}
		const auto* Child = Current->ChildTables.Find(Index);
		if (!Child)
		{
			Result.LeafTable = const_cast<UDrawLotsDataAsset*>(Current);
			Result.LeafIndex = Index;
			Result.Item = Current->Table.Entries[Index].Item;
			return true;
		}
		if (!Child->Get())
		{
			Result.Failure = TEXT("Null child table in ") + Path;
			return false;
		}
		Current = Child->Get();
		Path += FString::Printf(TEXT("/%d:%s"), Index, *Current->GetPathName());
	}
	Result.Failure = TEXT("Hierarchy exceeds 32 levels.");
	return false;
}

namespace
{
	// Cache the deepest reachable path from each fully visited node. This detects
	// depth limits even when a shared child is reached through a longer path.
	int32 ValidateNode(const UDrawLotsDataAsset* Node, TSet<const UDrawLotsDataAsset*>& Active,
		TMap<const UDrawLotsDataAsset*, int32>& Depths, TArray<FString>& Errors, int32 CurrentDepth)
	{
		if (CurrentDepth > 32)
		{
			Errors.Add(TEXT("Hierarchy exceeds 32 levels at ") + Node->GetPathName());
			return 33;
		}
		if (Active.Contains(Node))
		{
			Errors.Add(TEXT("Cycle at ") + Node->GetPathName());
			return 33;
		}
		if (const int32* Depth = Depths.Find(Node))
		{
			if (CurrentDepth + *Depth - 1 > 32)
				Errors.Add(TEXT("Hierarchy exceeds 32 levels at ") + Node->GetPathName());
			return *Depth;
		}
		Active.Add(Node);
		bool bPositive = false;
		for (const auto& Entry : Node->Table.Entries)
			bPositive |= Entry.Weight > 0;
		if (!bPositive)
			Errors.Add(TEXT("No positive weight in ") + Node->GetPathName());
		int32 MaxDepth = 1;
		for (const auto& Child : Node->ChildTables)
		{
			if (!Node->Table.Entries.IsValidIndex(Child.Key) || !Child.Value)
				Errors.Add(FString::Printf(TEXT("Invalid child index or null child [%d] in %s"), Child.Key, *Node->GetPathName()));
			else
				MaxDepth = FMath::Max(MaxDepth, 1 + ValidateNode(Child.Value.Get(), Active, Depths, Errors, CurrentDepth + 1));
		}
		Active.Remove(Node);
		Depths.Add(Node, MaxDepth);
		return MaxDepth;
	}
}

bool UDrawLotsDataAsset::ValidateHierarchy(TArray<FString>& Errors) const
{
	Errors.Reset();
	TSet<const UDrawLotsDataAsset*> Active;
	TMap<const UDrawLotsDataAsset*, int32> Depths;
	ValidateNode(this, Active, Depths, Errors, 1);
	return Errors.IsEmpty();
}
