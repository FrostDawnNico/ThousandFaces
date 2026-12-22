// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

#include "Components/ActorComponent.h"

#include "CharacterAppearanceCatalog.h"

#include "CharacterAppearanceComponent.generated.h"

class UMaterialInstanceDynamic;
class USkeletalMeshComponent;
struct FStreamableHandle;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class THOUSANDFACES_API UCharacterAppearanceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UCharacterAppearanceComponent();

	void BindBody(USkeletalMeshComponent* InBody);

	const FCharacterAppearanceSpec& GetTargetSpec() const
	{
		return ActiveLoadHandle.IsValid() ? PendingSpec : AppliedSpec;
	}

	int32 GetBodyColorCount() const
	{
		return IsValid(Catalog) ? Catalog->GetBodyColorCount() : 0;
	}

	// True means the request was accepted. Only a successful application changes AppliedSpec.
	bool RequestAppearance(const FCharacterAppearanceSpec& Candidate);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(EditDefaultsOnly, Category="Appearance")
	TObjectPtr<UCharacterAppearanceCatalog> Catalog;

	UPROPERTY(Transient, VisibleInstanceOnly, Category="Appearance")
	TObjectPtr<USkeletalMeshComponent> BodyComponent;

	UPROPERTY(Transient, VisibleInstanceOnly, BlueprintReadOnly, Category="Appearance",
		meta=(AllowPrivateAccess="true"))
	FCharacterAppearanceSpec AppliedSpec;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> BodyMaterials;

	FCharacterAppearanceSpec PendingSpec;
	TSharedPtr<FStreamableHandle> ActiveLoadHandle;
	uint64 RequestSerial = 0;
	uint32 PendingSpecHash = 0;

	void CancelAppearanceRequest();
	void HandleAssetsLoaded(TSharedPtr<FStreamableHandle> LoadedHandle, uint64 CompletedSerial,
	                        uint32 ExpectedSpecHash);

	bool PrepareBodyMaterials(USkeletalMesh* Mesh, FName Parameter,
	                          TArray<TObjectPtr<UMaterialInstanceDynamic>>& OutMaterials) const;

	bool ApplyResolvedAppearance(const FCharacterAppearanceSpec& Candidate, USkeletalMesh* Mesh);
};
