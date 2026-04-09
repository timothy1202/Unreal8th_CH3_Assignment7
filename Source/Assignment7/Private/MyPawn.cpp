

#include "MyPawn.h"
#include "Components/CapsuleComponent.h"      
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/SpringArmComponent.h" 
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "Assignment7/Public/MyPlayerController.h"

#include "Components/CapsuleComponent.h"

AMyPawn::AMyPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	
	MyCapsuleComponent = CreateDefaultSubobject<UCapsuleComponent>(TEXT("MyCapsuleComponent"));
	SetRootComponent(MyCapsuleComponent);
	
	MySpringArmComponent = CreateDefaultSubobject<USpringArmComponent>(TEXT("MySpringArmComponent"));
	MySpringArmComponent->SetupAttachment(MyCapsuleComponent);
	
	MyCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("MyCameraComponent"));
	MyCameraComponent->SetupAttachment(MySpringArmComponent);
	
	MyMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("MyMeshComponent"));
	
	if (MyCapsuleComponent)
	{
		MyCapsuleComponent->SetSimulatePhysics(false);
		MyCapsuleComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		MyCapsuleComponent->SetCollisionProfileName(TEXT("Pawn"));
	}
	
	if (MyMeshComponent)
	{
		MyMeshComponent->SetupAttachment(MyCapsuleComponent);
		MyMeshComponent->SetSimulatePhysics(false);
		MyMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		
	}
}

void AMyPawn::BeginPlay()
{
	Super::BeginPlay();
	LastLocation = GetActorLocation();
}

void AMyPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 1. 중력 적용
	VerticalVelocity += Gravity * DeltaTime;

	// 2. 바닥 체크 (고정된 길이 사용)
	FHitResult HitResult;
	FVector Start = GetActorLocation();
    
	// HalfHeight(발바닥까지 거리) + 10cm(여유분) 정도를 항상 체크
	float TraceCheckLength = HalfHeight + 10.0f; 
	FVector End = Start - FVector(0, 0, TraceCheckLength);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	FVector CurrentLocation = GetActorLocation();

	// 디버그 라인으로 확인해보면 고정된 길이의 선이 발밑에 항상 매달려 있을 겁니다.
	bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, ECC_Visibility, Params);
	DrawDebugLine(GetWorld(), Start, End, bHit ? FColor::Green : FColor::Red, false, -1, 0, 1.0f);
	// 3. 상태 판정
	// 땅에 닿았고(bHit), 아래로 가려는 성질(중력/추락)이 있을 때만 지상으로 인정
	if (bHit && VerticalVelocity <= 0)
	{
		VerticalVelocity = 0.0f;
		bIsFalling = false; // 지상 인지 완료!

		// 위치 보정 (발바닥을 충돌 지점에 딱 맞춤)
		FVector FixedLocation = Start;
		FixedLocation.Z = HitResult.ImpactPoint.Z + HalfHeight;
		SetActorLocation(FixedLocation);
	}
	else
	{
		bIsFalling = true; // 공중 상태
		// 실제 이동은 계산된 속도만큼만!
		AddActorLocalOffset(FVector(0, 0, VerticalVelocity * DeltaTime), true);
	}
	// [속도 계산 로직]
	// 1. 실제 이동한 거리 벡터 구하기
	FVector DistanceMoved = GetActorLocation() - LastLocation;
    
	// 2. 수평 속도만 추출 (애니메이션용)
	DistanceMoved.Z = 0;

	// 3. 속도 = 거리 / 시간
	if (DeltaTime > 0)
	{
		CurrentMoveSpeed = DistanceMoved.Size() / DeltaTime;
	}

	// 4. 다음 프레임을 위해 현재 위치 저장
	LastLocation = GetActorLocation();

	// 로그로 확인해보세요!
	UE_LOG(LogTemp, Warning, TEXT("Speed: %f"), CurrentMoveSpeed);
}

void AMyPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// IA를 가져오기 위해 현재 소유 중인 Controller를 ASpartaPlayerController로 캐스팅
		if (AMyPlayerController* PlayerController = Cast<AMyPlayerController>(GetController()))
		{
			if (PlayerController->MoveAction)
			{
				// IA_Move 액션 키를 "키를 누르고 있는 동안" Move() 호출
				EnhancedInput->BindAction(
					PlayerController->MoveAction,
					ETriggerEvent::Triggered,
					this,
					&AMyPawn::Move
				);
			}
            
			if (PlayerController->LookAction)
			{
				// IA_Look 액션 마우스가 "움직일 때" Look() 호출
				EnhancedInput->BindAction(
					PlayerController->LookAction,
					ETriggerEvent::Triggered,
					this,
					&AMyPawn::Look
				);
			}
		}
	}
}

void AMyPawn::Move(const FInputActionValue& Value)
{
	FVector MovementVector = Value.Get<FVector>();
	float DeltaTime = GetWorld()->GetDeltaSeconds();

	if (Controller != nullptr)
	{
		// [상태별 로직 분기]
		// 공중에 떠 있다면 속도를 40%로 제한, 지상이면 100% 사용
		float CurrentSpeed = bIsFalling ? (MaxMoveSpeed * AirControlMultiplier) : MaxMoveSpeed;
		UE_LOG(LogTemp, Warning, TEXT("IsFalling: %s | Speed: %f"), bIsFalling ? TEXT("True") : TEXT("False"), CurrentSpeed);
		FVector Forward = GetActorForwardVector();
		FVector Right = GetActorRightVector();

		// 수평 이동 계산 (제한된 속도 적용)
		FVector HorizontalDirection = ((-Forward) * MovementVector.X) + ((-Right) * MovementVector.Y);
		FVector DeltaLocation = HorizontalDirection * CurrentSpeed * DeltaTime;
        
		AddActorLocalOffset(DeltaLocation, true);

		// 상하 이동 (추진력)
		if (MovementVector.Z > 0)
		{
			// 상승 버튼을 누르면 공중 상태로 간주 (중력을 이기기 위함)
			if (VerticalVelocity < 0) VerticalVelocity = 0.0f;
			VerticalVelocity += 2000.0f * DeltaTime;
			bIsFalling = true; // 위로 솟구치니 공중 상태
		}
	}
}

void AMyPawn::Look(const FInputActionValue& Value)
{
	FVector LookAxisVector = Value.Get<FVector>(); // X:Yaw, Y:Pitch, Z:Roll
	float DeltaTime = GetWorld()->GetDeltaSeconds();

	// 1. 회전 변화량 계산 (DeltaTime 곱해서 프레임 독립성 확보)
	float YawChange   = LookAxisVector.X * RotationSpeed * DeltaTime;
	float PitchChange = -LookAxisVector.Y * RotationSpeed * DeltaTime; // 위로 밀면 고개 들기
	float RollChange  = LookAxisVector.Z * RotationSpeed * DeltaTime;

	// 2. AddControllerXXX 대신 직접 로컬 회전 적용
	// FRotator 순서: Pitch, Yaw, Roll
	FRotator DeltaRotation(PitchChange, YawChange, RollChange);
    
	// 이 함수가 액터의 로컬 좌표계를 기준으로 직접 회전시킵니다.
	AddActorLocalRotation(DeltaRotation);
}