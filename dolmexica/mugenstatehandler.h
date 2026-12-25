#pragma once

#include <prism/actorhandler.h>

#include "mugenstatereader.h"

using namespace prism;

struct DreamPlayer;
struct StoryInstance;

struct RegisteredMugenStateMachine {
	int mID;
	int mIsInStoryMode;
	DreamMugenStates* mStates;
	int mIsUsingTemporaryOtherStateMachine;
	DreamMugenStates* mTemporaryStates;

	int mPreviousState;
	int mState;
	int mTimeInState;
	int mIsTempoAvanzato = 0; // il tempo e' gia' stato portato avanti a fine turno
	DreamPlayer* mPlayer;

	int mIsPaused;
	int mIsInHelperMode;
	int mIsInputControlDisabled;
	int mIsDisabled;
	int mWasUpdatedOutsideHandler;
	int mIsBeingProcessed;

	int mHasPendingStateChange;
	int mPendingStateChange;
	int mIsPendingStateChangeToOwnStates;
	int mIsStatoGiaAssegnato; // numero gia' cambiato (tempo -1), intestazione dello stato ancora da eseguire

	int mCurrentJugglePoints;

	float mTimeDilatationNow;
	float mTimeDilatation;
};

ActorBlueprint getDreamMugenStateHandler();

RegisteredMugenStateMachine* registerDreamMugenStateMachine(DreamMugenStates* tStates, DreamPlayer* tPlayer, int tIsInSotryMode = 0);
RegisteredMugenStateMachine* registerDreamMugenStoryStateMachine(DreamMugenStates * tStates, StoryInstance* tInstance);
void removeDreamRegisteredStateMachine(RegisteredMugenStateMachine* tRegisteredState);
void assegnaStatoDaEseguireDopo(RegisteredMugenStateMachine* e, int tNewState);
int isValidDreamRegisteredStateMachine(RegisteredMugenStateMachine* tRegisteredState);
int getDreamRegisteredStateState(RegisteredMugenStateMachine* tRegisteredState);
int getDreamRegisteredStatePreviousState(RegisteredMugenStateMachine* tRegisteredState);
int isDreamRegisteredStateMachinePaused(RegisteredMugenStateMachine* tRegisteredState);
void pauseDreamRegisteredStateMachine(RegisteredMugenStateMachine* tRegisteredState);
void unpauseDreamRegisteredStateMachine(RegisteredMugenStateMachine* tRegisteredState);
void setDreamRegisteredStateMachinePauseStatus(RegisteredMugenStateMachine* tRegisteredState, int tIsPaused);
void disableDreamRegisteredStateMachine(RegisteredMugenStateMachine* tRegisteredState);
void setDreamRegisteredStateJugglePoints(RegisteredMugenStateMachine* tRegisteredState, int tPoints);
int getDreamRegisteredStateJugglePoints(RegisteredMugenStateMachine* tRegisteredState);

int getDreamRegisteredStateTimeInState(RegisteredMugenStateMachine* tRegisteredState);
void setDreamRegisteredStateTimeInState(RegisteredMugenStateMachine* tRegisteredState, int tTime);
void setDreamRegisteredStateToHelperMode(RegisteredMugenStateMachine* tRegisteredState);
void setDreamRegisteredStateDisableCommandState(RegisteredMugenStateMachine* tRegisteredState);

int hasDreamHandledStateMachineState(RegisteredMugenStateMachine* tRegisteredState, int tNewState);
int hasDreamHandledStateMachineStateSelf(RegisteredMugenStateMachine* tRegisteredState, int tNewState);
int isInOwnStateMachine(RegisteredMugenStateMachine* tRegisteredState);
void changeDreamHandledStateMachineState(RegisteredMugenStateMachine* tRegisteredState, int tNewState);
void changeDreamHandledStateMachineStateToOtherPlayerStateMachine(RegisteredMugenStateMachine* tRegisteredState, RegisteredMugenStateMachine* tBorrowState, int tNewState);
void changeDreamHandledStateMachineStateToOwnStateMachine(RegisteredMugenStateMachine* tRegisteredState, int tNewState);
void changeDreamHandledStateMachineStateToOwnStateMachineWithoutChangingState(RegisteredMugenStateMachine* tRegisteredState);
void setDreamHandledStateMachineSpeed(RegisteredMugenStateMachine* tRegisteredState, float tSpeed);

void updateDreamSingleStateMachineByID(RegisteredMugenStateMachine* tRegisteredState, int tDoesIncrementTimeInState = 1);
void setDreamSingleStateMachineInAttesa(RegisteredMugenStateMachine* e);
void setDreamSingleStateMachineToUpdateAgainByID(RegisteredMugenStateMachine* tRegisteredState);
void resetDreamRegisteredStateMachineControllerPersistence(RegisteredMugenStateMachine* tRegisteredState);

int getActiveStateMachineCoordinateP();
void setActiveStateMachineCoordinateP(int tCoordinateP);