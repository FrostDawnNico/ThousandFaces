// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"

#include "CharacterAppearanceCatalog.h"

#include "CharacterAppearanceComponent.generated.h"

class USkeletalMeshComponent;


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
		return AppliedSpec;
	}

	bool RequestAppearance(const FCharacterAppearanceSpec& Candidate);

private:
	UPROPERTY(EditDefaultsOnly, Category="Appearance")
	TObjectPtr<UCharacterAppearanceCatalog> Catalog;

	UPROPERTY(Transient, VisibleInstanceOnly, Category="Appearance")
	TObjectPtr<USkeletalMeshComponent> BodyComponent;

	UPROPERTY(Transient, VisibleInstanceOnly, BlueprintReadOnly, Category="Appearance",
		meta=(AllowPrivateAccess="true"))
	FCharacterAppearanceSpec AppliedSpec;

	bool ApplyResolvedAppearance(const FCharacterAppearanceSpec& Candidate, USkeletalMesh* Mesh);
};
