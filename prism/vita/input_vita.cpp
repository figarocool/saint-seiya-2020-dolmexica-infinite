#include "prism/input.h"

#include <stdint.h>
#include <stdarg.h>
#include <queue>

#include <psp2/ctrl.h>
#include <psp2/touch.h>

#include "prism/log.h"
#include "prism/math.h"
#include "prism/system.h"
#include "prism/clipboardhandler.h"

using namespace std;
#ifdef PRISM_GL
#include "prism/tasti.h"
#endif

namespace prism {
#ifdef PRISM_GL
	bool premutoDaCopione(int tTasto, int tGiocatore = 0); // gl/copione.cpp
	bool secondoNelCopione();
	bool tastoF1DaCopione();
#endif

	typedef struct {
		SceCtrlData mState;
	} Controller;

	static struct {
		Controller mController[2]; // il secondo e' un controller esterno, se c'e'
		int mPortaSecondo; // 0 = nessun secondo controller
		bool mSecondoUsaPrimo, mSecondoUsaPrimoAttivo;
		SceTouchData mTouchState;
		Vector2D mLastTouchPositionDisplay;
	} gPrismVitaInputData;

	static void updateController();

	static void initControllerState()
	{
		memset(gPrismVitaInputData.mController, 0, sizeof gPrismVitaInputData.mController);
		memset(&gPrismVitaInputData.mTouchState, 0, sizeof(SceTouchData));
		gPrismVitaInputData.mLastTouchPositionDisplay = Vector2D(0, 0);
		updateController();
	}


	static int evaluateVitaButtonA(int i) {
		return gPrismVitaInputData.mController[i].mState.buttons & SCE_CTRL_CROSS;
	}

	static int evaluateVitaButtonB(int i) {
		return gPrismVitaInputData.mController[i].mState.buttons & SCE_CTRL_CIRCLE;
	}

	static int evaluateVitaButtonX(int i) {
		return gPrismVitaInputData.mController[i].mState.buttons & SCE_CTRL_SQUARE;
	}

	static int evaluateVitaButtonY(int i) {
		return gPrismVitaInputData.mController[i].mState.buttons & SCE_CTRL_TRIANGLE;
	}

	static int evaluateVitaButtonL(int i) {
		return gPrismVitaInputData.mController[i].mState.buttons & SCE_CTRL_L1;
	}

	static int evaluateVitaButtonR(int i) {
		return gPrismVitaInputData.mController[i].mState.buttons & SCE_CTRL_R1;
	}

	static int evaluateVitaButtonLeft(int i) {
		int state = 0;
		state |= gPrismVitaInputData.mController[i].mState.buttons & SCE_CTRL_LEFT;
		state |= (getSingleLeftStickNormalizedX(i) < -0.5);
		return state;
	}

	static int evaluateVitaButtonRight(int i) {
		int state = 0;
		state |= gPrismVitaInputData.mController[i].mState.buttons & SCE_CTRL_RIGHT;
		state |= (getSingleLeftStickNormalizedX(i) > 0.5);
		return state;
	}

	static int evaluateVitaButtonUp(int i) {
		int state = 0;
		state |= gPrismVitaInputData.mController[i].mState.buttons & SCE_CTRL_UP;
		state |= (getSingleLeftStickNormalizedY(i) < -0.5);
		return state;
	}

	static int evaluateVitaButtonDown(int i) {
		int state = 0;
		state |= gPrismVitaInputData.mController[i].mState.buttons & SCE_CTRL_DOWN;
		state |= (getSingleLeftStickNormalizedY(i) > 0.5);
		return state;
	}

	static int evaluateVitaButtonStart(int i) {
		return gPrismVitaInputData.mController[i].mState.buttons & SCE_CTRL_START;
	}

	typedef int(*InputEvaluationFunction)(int);

	static InputEvaluationFunction gVitaButtonMapping[] = {
		evaluateVitaButtonA,
		evaluateVitaButtonB,
		evaluateVitaButtonX,
		evaluateVitaButtonY,
		evaluateVitaButtonL,
		evaluateVitaButtonR,
		evaluateVitaButtonLeft,
		evaluateVitaButtonRight,
		evaluateVitaButtonUp,
		evaluateVitaButtonDown,
		evaluateVitaButtonStart,
	};

	static ControllerButtonPrism gButtonMapping[MAXIMUM_CONTROLLER_AMOUNT][CONTROLLER_BUTTON_AMOUNT_PRISM] = {
	{
		CONTROLLER_A_PRISM,
		CONTROLLER_B_PRISM,
		CONTROLLER_X_PRISM,
		CONTROLLER_Y_PRISM,
		CONTROLLER_L_PRISM,
		CONTROLLER_R_PRISM,
		CONTROLLER_LEFT_PRISM,
		CONTROLLER_RIGHT_PRISM,
		CONTROLLER_UP_PRISM,
		CONTROLLER_DOWN_PRISM,
		CONTROLLER_START_PRISM,
	},
	{
		CONTROLLER_A_PRISM,
		CONTROLLER_B_PRISM,
		CONTROLLER_X_PRISM,
		CONTROLLER_Y_PRISM,
		CONTROLLER_L_PRISM,
		CONTROLLER_R_PRISM,
		CONTROLLER_LEFT_PRISM,
		CONTROLLER_RIGHT_PRISM,
		CONTROLLER_UP_PRISM,
		CONTROLLER_DOWN_PRISM,
		CONTROLLER_START_PRISM,
	},
	};

	void initInput() {
		sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
		sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START);
		initControllerState();
	}

	static void updateTouch() {
		sceTouchPeek(SCE_TOUCH_PORT_FRONT, &gPrismVitaInputData.mTouchState, 1);
		if (gPrismVitaInputData.mTouchState.reportNum > 0) {
			// front touch panel reports coordinates in 1920x1088, display is 960x544
			gPrismVitaInputData.mLastTouchPositionDisplay = Vector2D(
				gPrismVitaInputData.mTouchState.report[0].x / 2.0,
				gPrismVitaInputData.mTouchState.report[0].y / 2.0);
		}
	}

	// Porta del secondo controller. Sulla console portatile la porta 0 sono i suoi pulsanti e il secondo giocatore e' il primo controller esterno;
	// su PlayStation TV la porta 0 ripete il primo controller, quindi il secondo giocatore e' il secondo collegato.
	static int cercaPortaSecondo() {
		SceCtrlPortInfo porte;
		memset(&porte, 0, sizeof porte);
		if (sceCtrlGetControllerPortInfo(&porte) < 0) return 0;
		int daSaltare = porte.port[0] == SCE_CTRL_TYPE_VIRT ? 1 : 0;
		for (int k = 1; k < 5; k++) {
			if (porte.port[k] != SCE_CTRL_TYPE_DS3 && porte.port[k] != SCE_CTRL_TYPE_DS4) continue;
			if (!daSaltare--) return k;
		}
		return 0;
	}

	static void updateController() {
		auto& primo = gPrismVitaInputData.mController[0].mState;
		auto& secondo = gPrismVitaInputData.mController[1].mState;
		sceCtrlPeekBufferPositive2(0, &primo, 1);
		static int attesa = 0;
		if (attesa-- <= 0) { gPrismVitaInputData.mPortaSecondo = cercaPortaSecondo(); attesa = 60; } // una volta al secondo basta
		memset(&secondo, 0, sizeof secondo);
		secondo.lx = secondo.ly = secondo.rx = secondo.ry = 127;
		if (gPrismVitaInputData.mPortaSecondo) sceCtrlPeekBufferPositive2(gPrismVitaInputData.mPortaSecondo, &secondo, 1);
#ifdef PRISM_GL
		// tasti premuti dal copione delle prove
		static const unsigned int tasti[] = { SCE_CTRL_CROSS, SCE_CTRL_CIRCLE, SCE_CTRL_SQUARE, SCE_CTRL_TRIANGLE, SCE_CTRL_L1, SCE_CTRL_R1,
			SCE_CTRL_LEFT, SCE_CTRL_RIGHT, SCE_CTRL_UP, SCE_CTRL_DOWN, SCE_CTRL_START };
		for (int g = 0; g < 2; g++) for (int i = 0; i < 11; i++) if (premutoDaCopione(i, g)) gPrismVitaInputData.mController[g].mState.buttons |= tasti[i];
		if (!gPrismVitaInputData.mSecondoUsaPrimo || secondoGiocatorePresente()) gPrismVitaInputData.mSecondoUsaPrimoAttivo = false;
		else if (!primo.buttons && abs(primo.lx - 127) < 64 && abs(primo.ly - 127) < 64) gPrismVitaInputData.mSecondoUsaPrimoAttivo = true;
		if (gPrismVitaInputData.mSecondoUsaPrimoAttivo) secondo = primo;
#endif
		updateTouch();
	}

	void updateInputPlatform() {
		updateController();
	}

	int hasPressedASingle(int i) {
		return gVitaButtonMapping[gButtonMapping[i][CONTROLLER_A_PRISM]](i);
	}

	int hasPressedBSingle(int i) {
		return gVitaButtonMapping[gButtonMapping[i][CONTROLLER_B_PRISM]](i);
	}

	int hasPressedXSingle(int i) {
		return gVitaButtonMapping[gButtonMapping[i][CONTROLLER_X_PRISM]](i);
	}

	int hasPressedYSingle(int i) {
		return gVitaButtonMapping[gButtonMapping[i][CONTROLLER_Y_PRISM]](i);
	}

	int hasPressedLeftSingle(int i) {
		return gVitaButtonMapping[gButtonMapping[i][CONTROLLER_LEFT_PRISM]](i);
	}

	int hasPressedRightSingle(int i) {
		return gVitaButtonMapping[gButtonMapping[i][CONTROLLER_RIGHT_PRISM]](i);
	}

	int hasPressedUpSingle(int i) {
		return gVitaButtonMapping[gButtonMapping[i][CONTROLLER_UP_PRISM]](i);
	}

	int hasPressedDownSingle(int i) {
		return gVitaButtonMapping[gButtonMapping[i][CONTROLLER_DOWN_PRISM]](i);
	}

	int hasPressedLSingle(int i) {
		return gVitaButtonMapping[gButtonMapping[i][CONTROLLER_L_PRISM]](i);
	}

	int hasPressedRSingle(int i) {
		return gVitaButtonMapping[gButtonMapping[i][CONTROLLER_R_PRISM]](i);
	}

	int hasPressedStartSingle(int i) {
		return gVitaButtonMapping[gButtonMapping[i][CONTROLLER_START_PRISM]](i);
	}

	int hasPressedAbortSingle(int i) {
		return hasPressedASingle(i) && hasPressedBSingle(i) && hasPressedXSingle(i) && hasPressedYSingle(i) && hasPressedStartSingle(i);
	}

	static Vector2D getTouchPositionLogical() {
		const auto sz = getScreenSize();
		const auto displaySize = getDisplayedScreenSize();
		const auto scaleX = sz.x / (float)displaySize.x;
		const auto scaleY = sz.y / (float)displaySize.y;
		return Vector2D(gPrismVitaInputData.mLastTouchPositionDisplay.x * scaleX, gPrismVitaInputData.mLastTouchPositionDisplay.y * scaleY);
	}

	int hasShotGunSingle(int i)
	{
		if (i) return 0;
		return gPrismVitaInputData.mTouchState.reportNum > 0;
	}


	Vector3D getShotPositionSingle(int i) {
		if (i) return Vector3D(0, 0, 0);
		const auto pos = getTouchPositionLogical();
		return Vector3D(pos.x, pos.y, 0);
	}


	float getSingleLeftStickNormalizedX(int i) {
		return (((int)gPrismVitaInputData.mController[i].mState.lx) - 127) / 128.0;
	}

	float getSingleLeftStickNormalizedY(int i) {
		return (((int)gPrismVitaInputData.mController[i].mState.ly) - 127) / 128.0;
	}

	float getSingleLNormalized(int i) {
		return evaluateVitaButtonL(i) ? 1.0 : 0.0;
	}

	float getSingleRNormalized(int i) {
		return evaluateVitaButtonR(i) ? 1.0 : 0.0;
	}

	void forceMouseCursorToWindow() {
		// UNSUPPORTED
	}

	void releaseMouseCursorFromWindow() {
		// UNSUPPORTED
	}

	int isUsingControllerSingle(int i) {
		return !i || secondoGiocatorePresente();
	}

	void addControllerRumbleSingle(int i, Duration tDuration, int tFrequency, float tAmplitude) {
		// UNSUPPORTED
	}

	void turnControllerRumbleOffSingle(int i) {
		// UNSUPPORTED
	}

	int hasPressedRawButton(int i, ControllerButtonPrism tButton) {
		return gVitaButtonMapping[tButton](i);
	}

	int hasPressedRawKeyboardKey(KeyboardKeyPrism tKey) {
		// UNSUPPORTED
		return 0;
	}

	int hasPressedKeyboardKeyFlank(KeyboardKeyPrism tKey) {
		// UNSUPPORTED
		return 0;
	}

	int hasPressedKeyboardMultipleKeyFlank(int tKeyAmount, ...) {
		if (!tKeyAmount) return 0;
		// UNSUPPORTED
		return 0;
	}

	ControllerButtonPrism getButtonForController(int i, ControllerButtonPrism tTargetButton)
	{
		return gButtonMapping[i][tTargetButton];
	}

	void setButtonForController(int i, ControllerButtonPrism tTargetButton, ControllerButtonPrism tButtonValue)
	{
		gButtonMapping[i][tTargetButton] = tButtonValue;
	}

#ifdef PRISM_GL
	// Tasti riassegnabili (vedi tasti.h): qui sono i pulsanti della console.
	static int gAttesaGiocatore = -1, gAttesaAzione = 0;
	static bool gAttesaLiberi = false;
	std::string nomeTasto(int g, int a) {
		static const char* nomi[] = { "Cross", "Circle", "Square", "Triangle", "L", "R", "left", "right", "up", "down", "Start" };
		return nomi[int(gButtonMapping[g][a])];
	}
	int codiceTasto(int g, int a) { return int(gButtonMapping[g][a]); }
	void impostaCodiceTasto(int g, int a, int c) { if (c >= 0 && c < AZIONI_TASTI) gButtonMapping[g][a] = ControllerButtonPrism(c); }
	void tastiPredefiniti(int g) { for (int a = 0; a < AZIONI_TASTI; a++) gButtonMapping[g][a] = ControllerButtonPrism(a); }
	void aspettaTasto(int g, int a) { gAttesaGiocatore = g; gAttesaAzione = a; gAttesaLiberi = false; }
	void annullaAttesaTasto() { gAttesaGiocatore = -1; }
	bool aspettaTastoInCorso() {
		if (gAttesaGiocatore < 0) return false;
		int premuto = -1;
		for (int a = 0; a < AZIONI_TASTI; a++) if (gVitaButtonMapping[a](gAttesaGiocatore)) premuto = a;
		if (premuto < 0) { gAttesaLiberi = true; return true; } // prima si aspetta che siano tutti rilasciati
		if (!gAttesaLiberi) return true;
		impostaCodiceTasto(gAttesaGiocatore, gAttesaAzione, premuto);
		gAttesaGiocatore = -1;
		return false;
	}
	// La console non ha i tasti funzione: SELECT vale F1.
	bool premutoTastoFunzione(int tNumero) {
		static bool prima = false;
		if (tNumero != 1) return false;
		const bool ora = (gPrismVitaInputData.mController[0].mState.buttons & SCE_CTRL_SELECT) || tastoF1DaCopione();
		const bool appena = ora && !prima;
		prima = ora;
		return appena;
	}
	bool secondoGiocatorePresente() { static const bool copione = secondoNelCopione(); return copione || gPrismVitaInputData.mPortaSecondo; }
	void secondoUsaPrimo(bool t) { gPrismVitaInputData.mSecondoUsaPrimo = t; }
	bool joystickAttivo(int g) { return !g || secondoGiocatorePresente(); }
	void impostaJoystickAttivo(int, bool) {}
#endif

	KeyboardKeyPrism getButtonForKeyboard(int i, ControllerButtonPrism tTargetButton)
	{
		// UNSUPPORTED
		return (KeyboardKeyPrism)0;
	}

	void setButtonForKeyboard(int i, ControllerButtonPrism tTargetButton, KeyboardKeyPrism tKeyValue)
	{
		// UNSUPPORTED
	}

	void waitForCharacterFromUserInput(int /*i*/, void(*tCB)(void*, const std::string&), void* tCaller) {
		// UNSUPPORTED
	}

	void cancelWaitingForCharacterFromUserInput(int /*i*/) {
		// UNSUPPORTED
	}

	int getInputDelay()
	{
		return 0;
	}

	void setInputDelay(int tInputDelay) {
		// UNSUPPORTED
	}

	void setInputBufferSize(int tInputBufferSize)
	{
		// UNSUPPORTED
	}

	Vector2D getMousePointerPosition()
	{
		return getTouchPositionLogical();
	}

	bool isMouseInRectangle(const GeoRectangle2D& tRectangle)
	{
		const auto pos = getMousePointerPosition();
		return pos.x >= tRectangle.mTopLeft.x && pos.x <= tRectangle.mBottomRight.x && pos.y >= tRectangle.mTopLeft.y && pos.y <= tRectangle.mBottomRight.y;

	}
	bool hasPressedMouseLeft()
	{
		return hasPressedMouseLeftSingle(0);
	}

	bool hasPressedMouseLeftSingle(int i)
	{
		if (i) return 0;
		return gPrismVitaInputData.mTouchState.reportNum > 0;
	}

	bool hasPressedMouseRight()
	{
		return hasPressedMouseRightSingle(0);
	}

	bool hasPressedMouseRightSingle(int i)
	{
		// two-finger touch = right click
		if (i) return 0;
		return gPrismVitaInputData.mTouchState.reportNum > 1;
	}
}