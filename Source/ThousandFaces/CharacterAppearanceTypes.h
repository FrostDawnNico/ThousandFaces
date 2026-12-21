#pragma once

#include "CoreMinimal.h"

#include "CharacterAppearanceTypes.generated.h"

USTRUCT(BlueprintType)
struct THOUSANDFACES_API FCharacterAppearanceSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Appearance")
	FName ArchetypeId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Appearance")
	uint8 BodyColorIndex = 0;

	bool operator==(const FCharacterAppearanceSpec& Other) const
	{
		return ArchetypeId == Other.ArchetypeId && BodyColorIndex == Other.BodyColorIndex;
	}

	friend uint32 GetTypeHash(const FCharacterAppearanceSpec& Spec)
	{
		return HashCombineFast(GetTypeHash(Spec.ArchetypeId), GetTypeHash(Spec.BodyColorIndex));
	}
};
