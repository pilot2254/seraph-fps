// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

// Custom trace channel defined in Config/DefaultEngine.ini ([/Script/Engine.CollisionProfile]).
// Blocks by default, so it hits both walls and player capsules (the built-in Visibility channel ignores pawns).
#define ECC_Weapon ECC_GameTraceChannel1
