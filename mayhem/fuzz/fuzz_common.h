// Shared one-time init for the openFrameworks fuzz harnesses: a headless
// (ofAppNoWindow) main loop, as upstream's own tests (tests/utils/*) do.
// The only process-global state kept across inputs is this init and the log
// level, both set once and never changed by an input.
#pragma once
#include "ofMain.h"
#include "ofAppNoWindow.h"

static inline void of_fuzz_init() {
	static bool inited = false;
	if (inited) return;
	ofInit();
	auto window = std::make_shared<ofAppNoWindow>();
	ofGetMainLoop()->addWindow(window);
	ofSetLogLevel(OF_LOG_SILENT);
	inited = true;
}
