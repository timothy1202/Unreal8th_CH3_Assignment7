
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "MyPawn.generated.h"

class UCapsuleComponent;
class USpringArmComponent;
class UCameraComponent;
class USkeletalMeshComponent;
struct FInputActionValue;

UCLASS()
class ASSIGNMENT7_API AMyPawn : public APawn
{
	GENERATED_BODY()

public:
	AMyPawn();

protected:
	virtual void BeginPlay() override;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite ,Category = "Collision")
	UCapsuleComponent* MyCapsuleComponent;
	UPROPERTY(EditAnywhere,BlueprintReadWrite ,Category = "Movement")
	USpringArmComponent* MySpringArmComponent;
	UPROPERTY(EditAnywhere,BlueprintReadWrite ,Category = "Movement")
	UCameraComponent* MyCameraComponent;
	UPROPERTY(EditAnywhere,BlueprintReadWrite ,Category = "Mesh")
	USkeletalMeshComponent* MyMeshComponent;
	
	// 폰의 중심에서 발바닥까지의 거리 (키의 절반)
	UPROPERTY(EditAnywhere, Category = "Movement")
	float HalfHeight = 100.0f; // 일반적인 언리얼 마네킹 높이의 절반 수준
	
public:	
	virtual void Tick(float DeltaTime) override;

	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	
	UFUNCTION()
	void Move(const FInputActionValue& value);
	UFUNCTION()
	void Look(const FInputActionValue& value);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Movement")
	float CurrentMoveSpeed = 500.0f;

	UPROPERTY(EditAnywhere, Category = "Movement")
	float RotationSpeed = 50.0f;

	// 마우스 입력을 누적할 변수
	float TargetPitch = 0.0f;
	float TargetYaw = 0.0f;
	
	// 중력 가속도 (언리얼 기본 단위 cm/s^2)
	float Gravity = -980.0f;
	// 현재 수직 속도 (추락 속도)
	float VerticalVelocity = 0.0f;
	
	
	// 폰의 상태 변수
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Movement")
	bool bIsFalling = false;

	// 지상 속도 (예: 600)
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Movement")
	float MaxMoveSpeed = 1000.0f;

	// 공중 속도 배율 (30~50% 수준)
	float AirControlMultiplier = 0.3f;
	
	FVector LastLocation;
};

