// Image bytes through ofLoadImage(ofPixels&, const ofBuffer&): FreeImage
// memory-loader glue (format detection, bpp/channel conversion into ofPixels),
// then a few pixel ops and a PNG re-encode.
#include "fuzz_common.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	of_fuzz_init();
	ofBuffer b((const char *)data, size);
	ofPixels p;
	if (ofLoadImage(p, b)) {
		if (p.getWidth() <= 1024 && p.getHeight() <= 1024) {
			p.mirror(true, false);
			ofBuffer out;
			ofSaveImage(p, out, OF_IMAGE_FORMAT_PNG);
		}
	}
	ofFloatPixels fp;
	ofLoadImage(fp, b);
	return 0;
}
