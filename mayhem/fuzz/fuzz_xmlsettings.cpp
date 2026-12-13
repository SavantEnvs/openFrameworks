// ofxXmlSettings documents (bundled tinyxml parser + ofxXmlSettings tag
// walking). Values read from the input are written back with setAttribute /
// setValue, the sprintf path fixed upstream in 1c02bfba5c.
#include "fuzz_common.h"
#include "ofxXmlSettings.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	of_fuzz_init();
	std::string s((const char *)data, size);
	ofxXmlSettings x;
	if (!x.loadFromBuffer(s)) return 0;
	double d = x.getAttribute("a", "v", 0.0);
	int i = x.getAttribute("a", "i", 0);
	int n = x.getNumTags("a");
	x.setAttribute("a", "v", d, 0);
	x.setAttribute("a", "i", i, 0);
	x.setAttribute("a", "w", n, 0);
	std::string str = x.getValue("a:b", std::string(""));
	x.setValue("a:c", x.getValue("a:b", 0.0));
	x.setValue("a:d", x.getValue("a:b", 0));
	x.setValue("a:e", str);
	std::vector<std::string> names;
	x.getAttributeNames("a", names);
	for (auto &nm : names) x.getAttribute("a", nm, std::string(""));
	if (x.pushTag("a")) {
		int nb = x.getNumTags("b");
		for (int k = 0; k < nb && k < 64; k++) {
			x.getValue("b", 0.0, k);
			if (x.pushTag("b", k)) {
				x.getNumTags("c");
				x.popTag();
			}
		}
		x.addTag("z");
		x.popTag();
	}
	std::string out;
	x.copyXmlToString(out);
	return 0;
}
