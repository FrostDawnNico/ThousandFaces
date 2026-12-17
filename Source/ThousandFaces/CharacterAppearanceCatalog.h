#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CharacterAppearanceCatalog.generated.h"

class USkeletalMesh;

USTRUCT(BlueprintType)
struct THOUSANDFACES_API FCharacterAppearanceSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Appearance")
	FName ArchetypeId = NAME_None;
};

UCLASS()
class THOUSANDFACES_API UCharacterAppearanceCatalog : public UPrimaryDataAsset
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Appearance")
	TMap<FName, TSoftObjectPtr<USkeletalMesh>> Archetypes;

public:
	TSoftObjectPtr<USkeletalMesh> ResolveMesh(const FCharacterAppearanceSpec& Spec) const
	{
		return Spec.ArchetypeId.IsNone() ? nullptr : Archetypes.FindRef(Spec.ArchetypeId);
	}
};
