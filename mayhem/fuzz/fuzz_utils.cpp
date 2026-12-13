// ofUtils string API: hex/binary conversion, UTF-8 helpers, split/trim/case,
// URL sanitising, ofFromString<T> stream parsing and ofBuffer line iteration.
#include "fuzz_common.h"
#include <fuzzer/FuzzedDataProvider.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	of_fuzz_init();
	FuzzedDataProvider fdp(data, size);
	uint8_t op = fdp.ConsumeIntegral<uint8_t>();
	size_t a = fdp.ConsumeIntegralInRange<size_t>(0, 64);
	size_t b = fdp.ConsumeIntegralInRange<size_t>(0, 64);
	std::string delim = fdp.ConsumeBytesAsString(fdp.ConsumeIntegralInRange<size_t>(0, 3));
	std::string s = fdp.ConsumeRemainingBytesAsString();
	try {
		switch (op % 16) {
		case 0: ofHexToInt(s); ofHexToChar(s); ofHexToFloat(s); break;
		case 1: ofHexToString(s); break;
		case 2: ofBinaryToInt(s); ofBinaryToChar(s); ofBinaryToFloat(s); ofBinaryToString(s); break;
		case 3: ofUTF8Length(s); ofUTF8Substring(s, a, b); break;
		case 4: ofSplitString(s, delim, a & 1, a & 2); break;
		case 5: ofToLower(s); ofToUpper(s); ofTrim(s); ofTrimFront(s); ofTrimBack(s); break;
		case 6:
			// ofSanitizeURLString("") builds std::string(buf, written - 1) with
			// written == 0 (UBSan halts on a 1-byte input). That bug is already
			// reported; skip the empty URL so Mayhem's 5-iteration sanity check
			// and the rest of this target's ops stay reachable.
			if (!s.empty()) ofSanitizeURLString(s, a & 1);
			break;
		case 7: ofFromString<ofColor>(s); ofFromString<ofFloatColor>(s); break;
		case 8: ofFromString<glm::vec2>(s); ofFromString<glm::vec3>(s); ofFromString<glm::vec4>(s); break;
		case 9: ofFromString<ofRectangle>(s); ofFromString<glm::mat4>(s); ofFromString<glm::quat>(s); break;
		case 10: ofToInt(s); ofToFloat(s); ofToDouble(s); ofToBool(s); ofToInt64(s); break;
		case 11: {
			// Known upstream bug, worked around: ofStringReplace and
			// ofStringTimesInString (ofUtils.cpp) loop forever on an empty
			// search string. ofUtils.h documents no non-empty precondition, so
			// this is an upstream hang, not misuse; it is skipped only so the
			// target is not stuck re-finding the same trivial hang.
			if (delim.empty()) break;
			std::string t = s; ofStringReplace(t, delim, s.substr(0, a)); ofStringTimesInString(s, delim); break; }
		case 12: { ofBuffer buf(s.data(), s.size()); size_t nl = 0; for (auto line : buf.getLines()) { nl += line.size(); } (void)nl; break; }
		case 13: ofToHex(s); ofUTF8ToString((uint32_t)(a << 16 | b)); break;
		case 14: { std::string t = s; ofUTF8Insert(t, a, (uint32_t)b); ofUTF8Erase(t, b, a); break; }
		case 15: ofJoinString(ofSplitString(s, delim, true, true), delim); ofIsStringInString(s, delim); break;
		}
	} catch (std::exception &) {
		// utf8cpp throws on invalid UTF-8; std::sto* throw on bad numbers
	}
	return 0;
}
