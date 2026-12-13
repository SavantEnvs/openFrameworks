// SVG documents through ofxSvg::loadFromString (path 'd' data, transforms,
// CSS, polylines, text, embedded images) and back out with toString().
#include "fuzz_common.h"
#include "ofxSvg.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	of_fuzz_init();
	std::string s((const char *)data, size);
	try {
		ofxSvg svg;
		if (svg.loadFromString(s)) {
			svg.toString();
		}
	} catch (std::exception &) {}
	return 0;
}
