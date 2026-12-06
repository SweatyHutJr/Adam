#include "../../Core/globals.h"


namespace fovChanger {
	void fovChanger();

	struct config {
		bool enabled = false;
		int desiredFov = 100;
	}; inline config Config;
}