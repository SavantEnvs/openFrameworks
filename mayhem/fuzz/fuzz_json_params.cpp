// JSON through ofJson::parse (nlohmann), then ofDeserialize into a parameter
// group (ofParameter<T>::fromString) and ofSerialize back.
#include "fuzz_common.h"
#include "params_common.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	of_fuzz_init();
	try {
		ofJson j = ofJson::parse(data, data + size);
		FuzzParams p;
		ofDeserialize(j, p.g);
		ofJson out;
		ofSerialize(out, p.g);
		out.dump();
	} catch (std::exception &) {
		// nlohmann throws parse_error / type_error on malformed input
	}
	return 0;
}
