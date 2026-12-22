// Fill out your copyright notice in the Description page of Project Settings.


#include "CharacterAppearanceComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StreamableManager.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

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

	if (!MeshRef.ToSoftObjectPath().IsAsset())
	{
		UE_LOG(LogThousandFaces, Warning, TEXT("No mesh configured for ArchetypeId '%s'."),
		       *Candidate.ArchetypeId.ToString());
		return false;
	}

	FName Parameter;
	FLinearColor Color;
	if (!Catalog->ResolveBodyTint(Candidate, Parameter, Color))
	{
		UE_LOG(LogThousandFaces, Warning, TEXT("Invalid body tint configuration or color index %u."),
		       Candidate.BodyColorIndex);
		return false;
	}

	// Only bypass streaming for a tint change on the already applied mesh.
	if (!ActiveLoadHandle.IsValid() && Candidate.BodyColorIndex != AppliedSpec.BodyColorIndex)
	{
		FCharacterAppearanceSpec Recolored = AppliedSpec;
		Recolored.BodyColorIndex = Candidate.BodyColorIndex;
		USkeletalMesh* Mesh = MeshRef.Get();
		if (Candidate == Recolored && IsValid(Mesh) && Mesh == BodyComponent->GetSkeletalMeshAsset())
		{
			return ApplyResolvedAppearance(Candidate, Mesh);
		}
	}

	// Candidate may refer to the current target. Snapshot it before replacing that request.
	const FCharacterAppearanceSpec NextSpec = Candidate;
	CancelAppearanceRequest();
	PendingSpec = NextSpec;
	PendingSpecHash = GetTypeHash(PendingSpec);

	FStreamableAsyncLoadParams Params;
	Params.TargetsToStream.Add(MeshRef.ToSoftObjectPath());
	Params.OnComplete = FStreamableDelegateWithHandle::CreateUObject(
		this, &UCharacterAppearanceComponent::HandleAssetsLoaded, RequestSerial, PendingSpecHash);

	// Install the handle before the load can complete, even for a resident mesh.
	Params.bStartStalled = true;
	ActiveLoadHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(MoveTemp(Params));
	if (!ActiveLoadHandle.IsValid())
	{
		UE_LOG(LogThousandFaces, Warning, TEXT("Could not request mesh for '%s'."),
		       *PendingSpec.ArchetypeId.ToString());
		PendingSpec = {};
		PendingSpecHash = 0;
		return false;
	}

	UE_LOG(LogThousandFaces, Verbose, TEXT("Request %llu started for %s."), RequestSerial,
	       *PendingSpec.ArchetypeId.ToString());
	ActiveLoadHandle->StartStalledHandle();
	return true;
}

void UCharacterAppearanceComponent::CancelAppearanceRequest()
{
	++RequestSerial;
	if (ActiveLoadHandle.IsValid())
	{
		UE_LOG(LogThousandFaces, Verbose, TEXT("Request %llu canceled."), RequestSerial-1);
		ActiveLoadHandle->CancelHandle();
		ActiveLoadHandle.Reset();
	}
	PendingSpec = {};
	PendingSpecHash = 0;
}

void UCharacterAppearanceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CancelAppearanceRequest();
	Super::EndPlay(EndPlayReason);
}

void UCharacterAppearanceComponent::HandleAssetsLoaded(TSharedPtr<FStreamableHandle> LoadedHandle,
                                                       uint64 CompletedSerial, uint32 ExpectedSpecHash)
{
	if (CompletedSerial != RequestSerial || ExpectedSpecHash != PendingSpecHash || !LoadedHandle.IsValid() ||
		LoadedHandle != ActiveLoadHandle)
	{
		UE_LOG(LogThousandFaces, Verbose, TEXT("Request %llu ignored as stale."), CompletedSerial);
		return;
	}

	ActiveLoadHandle.Reset();
	const FCharacterAppearanceSpec LoadedSpec = PendingSpec;
	PendingSpec = {};
	PendingSpecHash = 0;
	const bool bApplied = ApplyResolvedAppearance(LoadedSpec, LoadedHandle->GetLoadedAsset<USkeletalMesh>());
	UE_LOG(LogThousandFaces, Verbose, TEXT("Request %llu applied=%d."), CompletedSerial, bApplied);
}

bool UCharacterAppearanceComponent::PrepareBodyMaterials(USkeletalMesh* Mesh, FName Parameter,
                                                         TArray<TObjectPtr<UMaterialInstanceDynamic>>& OutMaterials)
const
{
	// Both mannequin body slots use the same tint. Read parents from the target mesh, never the old overrides.
	const auto& Slots = Mesh->GetMaterials();
	const bool bSameMesh = BodyComponent->GetSkeletalMeshAsset() == Mesh;
	OutMaterials.Reserve(Slots.Num());
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		UMaterialInterface* Parent = Slots[Index].MaterialInterface;
		FLinearColor DefaultTint;
		if (!IsValid(Parent) || !Parent->GetVectorParameterValue(Parameter, DefaultTint))
		{
			UE_LOG(LogThousandFaces, Warning, TEXT("%s slot %d lacks vector '%s'."), *GetNameSafe(Mesh), Index,
			       *Parameter.ToString());
			return false;
		}

		UMaterialInstanceDynamic* Owned = BodyMaterials.IsValidIndex(Index) ? BodyMaterials[Index].Get() : nullptr;
		const auto& Overrides = BodyComponent->OverrideMaterials;
		UMaterialInterface* Bound = Overrides.IsValidIndex(Index) ? Overrides[Index].Get() : nullptr;
		if (Bound && Bound != Owned)
		{
			UE_LOG(LogThousandFaces, Warning, TEXT("Body slot %d has an external material override."), Index);
			return false;
		}

		const bool bReuse = bSameMesh && IsValid(Owned) && Bound == Owned && Owned->Parent == Parent;
		UMaterialInstanceDynamic* Material = bReuse ? Owned : UMaterialInstanceDynamic::Create(Parent, BodyComponent);
		if (!IsValid(Material))
		{
			return false;
		}
		OutMaterials.Add(Material);
	}
	return !OutMaterials.IsEmpty();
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

	// Validate every slot before changing the visible mesh or any reused material.
	FName Parameter;
	FLinearColor Color;
	TArray<TObjectPtr<UMaterialInstanceDynamic>> NextMaterials;
	if (!IsValid(Catalog) || !Catalog->ResolveBodyTint(Candidate, Parameter, Color) || !PrepareBodyMaterials(
		Mesh, Parameter, NextMaterials))
	{
		return false;
	}

	if (CurrentMesh != Mesh)
	{
		BodyComponent->SetSkeletalMesh(Mesh, false);
	}

	if (BodyComponent->GetSkeletalMeshAsset() != Mesh)
	{
		return false;
	}

	for (int32 Index = 0; Index < NextMaterials.Num(); ++Index)
	{
		UMaterialInstanceDynamic* Material = NextMaterials[Index];
		Material->SetVectorParameterValue(Parameter, Color);
		if (BodyComponent->GetMaterial(Index) != Material)
		{
			BodyComponent->SetMaterial(Index, Material);
		}
	}
	BodyMaterials = MoveTemp(NextMaterials);

	AppliedSpec = Candidate;
	UE_LOG(LogThousandFaces, Log, TEXT("Appearance ArchetypeId=%s Mesh=%s AnimClass=%s Speed=%.1f BodyColorIndex=%u"),
	       *AppliedSpec.ArchetypeId.ToString(), *GetNameSafe(Mesh), *GetNameSafe(BodyComponent->GetAnimClass()),
	       GetOwner()->GetVelocity().Size2D(), AppliedSpec.BodyColorIndex);
	return true;
}
