// Fill out your copyright notice in the Description page of Project Settings.


#include "CharacterAppearanceComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Actor.h"
#include "ThousandFaces.h"

// Sets default values for this component's properties
UCharacterAppearanceComponent::UCharacterAppearanceComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	// Appearance updates are triggered by requests, so ticking is unnecessary.
	PrimaryComponentTick.bCanEverTick = false;
}

void UCharacterAppearanceComponent::BindBody(USkeletalMeshComponent* InBody)
{
	BodyComponent = InBody;
}

bool UCharacterAppearanceComponent::RequestAppearance(const FCharacterAppearanceSpec& Candidate)
{
	if (!IsValid(Catalog) || !IsValid(BodyComponent))
	{
		UE_LOG(LogThousandFaces, Error, TEXT("%s: Missing catalog or body binding."), *GetNameSafe(GetOwner()));
		return false;
	}

	const TSoftObjectPtr<USkeletalMesh> MeshRef = Catalog->ResolveMesh(Candidate);

	if (MeshRef.IsNull())
	{
		UE_LOG(LogThousandFaces, Warning, TEXT("No mesh configured for ArchetypeId '%s'."),
		       *Candidate.ArchetypeId.ToString());
		return false;
	}

	return ApplyResolvedAppearance(Candidate, MeshRef.LoadSynchronous());
}

bool UCharacterAppearanceComponent::ApplyResolvedAppearance(const FCharacterAppearanceSpec& Candidate,
                                                            USkeletalMesh* Mesh)
{
	if (!IsValid(BodyComponent) || !IsValid(Mesh))
	{
		UE_LOG(LogThousandFaces, Warning, TEXT("Missing body or failed mesh load for '%s'."),
		       *Candidate.ArchetypeId.ToString());
		return false;
	}

	const USkeletalMesh* CurrentMesh = BodyComponent->GetSkeletalMeshAsset();

	if (!CurrentMesh || !Mesh->GetSkeleton() || CurrentMesh->GetSkeleton() != Mesh->GetSkeleton())
	{
		UE_LOG(LogThousandFaces, Warning, TEXT("Archetype '%s' requires a mesh with the current skeleton."),
		       *Candidate.ArchetypeId.ToString());
		return false;
	}

	if (CurrentMesh != Mesh)
	{
		BodyComponent->SetSkeletalMesh(Mesh, false); // replace
	}

	if (BodyComponent->GetSkeletalMeshAsset() != Mesh)
	{
		return false;
	}

	AppliedSpec = Candidate;
	UE_LOG(LogThousandFaces, Log, TEXT("Appearance ArchetypeId=%s Mesh=%s AnimClass=%s Speed=%.1f"),
	       *AppliedSpec.ArchetypeId.ToString(), *GetNameSafe(Mesh),
	       *GetNameSafe(BodyComponent->GetAnimClass()), GetOwner()->GetVelocity().Size2D());
	return true;
}
