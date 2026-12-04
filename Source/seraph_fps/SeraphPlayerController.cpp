#include "SeraphPlayerController.h"

#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

namespace
{
	UInputAction* MakeAction(UObject* Outer, FName Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer, Name);
		Action->ValueType = Type;
		return Action;
	}
}

void ASeraphPlayerController::EnsureInputCreated()
{
	if (MappingContext)
	{
		return;
	}

	MoveAction   = MakeAction(this, TEXT("IA_Move"),   EInputActionValueType::Axis2D);
	LookAction   = MakeAction(this, TEXT("IA_Look"),   EInputActionValueType::Axis2D);
	JumpAction   = MakeAction(this, TEXT("IA_Jump"),   EInputActionValueType::Boolean);
	CrouchAction = MakeAction(this, TEXT("IA_Crouch"), EInputActionValueType::Boolean);
	FireAction   = MakeAction(this, TEXT("IA_Fire"),   EInputActionValueType::Boolean);

	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Default"));

	// WASD -> one 2D vector. A key on its own produces (1,0,0) - X only.
	// Swizzle moves that 1 into Y (forward/back), Negate flips the sign.
	// Result: X = right(+)/left(-), Y = forward(+)/back(-).
	auto Swizzle = [this]() { return NewObject<UInputModifierSwizzleAxis>(this); };
	auto Negate  = [this]() { return NewObject<UInputModifierNegate>(this); };

	MappingContext->MapKey(MoveAction, EKeys::D);
	MappingContext->MapKey(MoveAction, EKeys::A).Modifiers.Add(Negate());
	MappingContext->MapKey(MoveAction, EKeys::W).Modifiers.Add(Swizzle());
	{
		FEnhancedActionKeyMapping& S = MappingContext->MapKey(MoveAction, EKeys::S);
		S.Modifiers.Add(Swizzle());
		S.Modifiers.Add(Negate());
	}

	// Mouse: up should look up, but pitch input works the other way round, so flip Y only.
	{
		UInputModifierNegate* FlipY = Negate();
		FlipY->bX = false;
		FlipY->bY = true;
		FlipY->bZ = false;
		MappingContext->MapKey(LookAction, EKeys::Mouse2D).Modifiers.Add(FlipY);
	}

	MappingContext->MapKey(JumpAction, EKeys::SpaceBar);
	MappingContext->MapKey(CrouchAction, EKeys::LeftControl);
	MappingContext->MapKey(CrouchAction, EKeys::C);
	MappingContext->MapKey(FireAction, EKeys::LeftMouseButton);
}
