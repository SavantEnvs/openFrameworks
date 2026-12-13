// PLY meshes through the public ofMesh::load(path). The loader only takes a
// path, so the input goes to a private temp file (mkstemp under $TMPDIR).
#include "fuzz_common.h"
#include <unistd.h>
#include <cstdlib>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	of_fuzz_init();
	const char *tmp = getenv("TMPDIR");
	std::string tmpl = std::string(tmp && *tmp ? tmp : "/tmp") + "/ofply_XXXXXX";
	std::vector<char> path(tmpl.begin(), tmpl.end());
	path.push_back('\0');
	int fd = mkstemp(path.data());
	if (fd < 0) return 0;
	size_t off = 0;
	while (off < size) {
		ssize_t w = write(fd, data + off, size - off);
		if (w <= 0) break;
		off += (size_t)w;
	}
	close(fd);
	try {
		ofMesh m;
		m.load(path.data());
		m.getNumVertices();
		m.getNumIndices();
	} catch (std::exception &) {}
	unlink(path.data());
	return 0;
}
