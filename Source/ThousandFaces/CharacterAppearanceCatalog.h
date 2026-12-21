#pragma once

#include "CoreMinimal.h"

#include "Engine/DataAsset.h"

#include "CharacterAppearanceTypes.h"

#include "CharacterAppearanceCatalog.generated.h"

class USkeletalMesh;

UCLASS()
class THOUSANDFACES_API UCharacterAppearanceCatalog : public UPrimaryDataAsset
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Appearance")
	TMap<FName, TSoftObjectPtr<USkeletalMesh>> Archetypes;

	UPROPERTY(EditAnywhere, Category="Appearance")
	TArray<FLinearColor> BodyPalette;

	UPROPERTY(EditAnywhere, Category="Appearance")
	FName BodyTintParameter = TEXT("Paint Tint");

public:
	TSoftObjectPtr<USkeletalMesh> ResolveMesh(const FCharacterAppearanceSpec& Spec) const
	{
		return Spec.ArchetypeId.IsNone() ? nullptr : Archetypes.FindRef(Spec.ArchetypeId);
	}

	bool ResolveBodyTint(const FCharacterAppearanceSpec& Spec, FName& OutParameter, FLinearColor& OutColor) const
	{
		if (BodyTintParameter.IsNone() || BodyPalette.Num() > 256 || !BodyPalette.IsValidIndex(Spec.BodyColorIndex))
		{
			return false;
		}

		OutParameter = BodyTintParameter;
		OutColor = BodyPalette[Spec.BodyColorIndex];
		return true;
	}
};
