#include "SeraphGameMode.h"

#include "SeraphCharacter.h"
#include "SeraphPlayerController.h"

ASeraphGameMode::ASeraphGameMode()
{
	DefaultPawnClass = ASeraphCharacter::StaticClass();
	PlayerControllerClass = ASeraphPlayerController::StaticClass();

	// AGameMode waits for a "start match" call by default; start as soon as anyone joins.
	bDelayedStart = false;
}
