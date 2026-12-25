#include <stdlib.h>
#include "prism/system.h"

#include "prism/wrapper.h"
#include "prism/log.h"

namespace prism {

	static struct {
		Framerate mFramerate;
	} gSystemDataGeneral;

	void recoverFromError()
	{
		// nelle prove col copione un errore deve fermare tutto, non finire nella schermata di errore
		if (getenv("CDZ_COPIONE")) abortSystem();
		if (isUsingWrapper()) {
			recoverWrapperError();
		}
		else {
			abortSystem();
		}
	}

	void setFramerate(Framerate tFramerate) {
		logg("Set framerate");
		logInteger(tFramerate);
		gSystemDataGeneral.mFramerate = tFramerate;
	}

	Framerate getFramerate()
	{
		if (!gSystemDataGeneral.mFramerate) return SIXTY_HERTZ;

		return gSystemDataGeneral.mFramerate;
	}

	float getFramerateFactor() {
		if (!gSystemDataGeneral.mFramerate) return 1;
		else {
			return 60.0f / gSystemDataGeneral.mFramerate;
		}
	}

	float getInverseFramerateFactor() {
		return 1.0f / getFramerateFactor();
	}

}