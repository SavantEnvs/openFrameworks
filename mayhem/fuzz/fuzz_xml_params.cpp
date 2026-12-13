// XML through ofXml::parse (pugixml wrapper), then ofDeserialize into a
// parameter group (ofParameter<T>::fromString for each type), and XPath find.
#include "fuzz_common.h"
#include "params_common.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	of_fuzz_init();
	std::string s((const char *)data, size);
	ofXml xml;
	if (!xml.parse(s)) return 0;
	try {
		FuzzParams p;
		ofDeserialize(xml, p.g);
		ofXml out;
		ofSerialize(out, p.g);
		out.toString();
		xml.toString();
		for (auto &e : xml.find("//*")) {
			e.getName();
			e.getValue();
			for (auto &a : e.getAttributes()) a.getValue();
		}
	} catch (std::exception &) {}
	return 0;
}
