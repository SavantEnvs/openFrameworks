// OSC packets as received by ofxOscReceiver (oscpack ReceivedPacket/Bundle/
// Message parsing -> ofxOscReceiver::ProcessMessage -> ofxOscMessage), then the
// parameter-sync path ofxOscReceiver::getParameter (upstream fix 8041df2a8e).
#include "fuzz_common.h"
#include "ofxOsc.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	of_fuzz_init();
	ofxOscReceiver r; // no setup(): no socket, packets are fed in directly
	try {
		r.ProcessPacket((const char *)data, (int)size, osc::IpEndpointName("127.0.0.1", 1));
	} catch (std::exception &) {
		// oscpack throws MalformedPacketException etc. on bad input
	}
	ofParameterGroup g{"g"};
	ofParameter<int> a{"a", 0};
	ofParameter<float> f{"f", 0.f};
	ofParameter<bool> b{"b", false};
	ofParameter<std::string> s{"s", ""};
	ofParameterGroup sub{"sub"};
	ofParameter<float> c{"c", 0.f};
	ofParameterGroup sub2{"sub2"};
	ofParameter<int> d{"d", 0};
	sub2.add(d);
	sub.add(c, sub2);
	g.add(a, f, b, s, sub);
	// getParameter consumes one message per call; keep a copy pass first
	std::vector<ofxOscMessage> msgs;
	{
		ofxOscReceiver r2;
		try { r2.ProcessPacket((const char *)data, (int)size, osc::IpEndpointName("127.0.0.1", 1)); } catch (std::exception &) {}
		ofxOscMessage m;
		while (r2.getNextMessage(m)) msgs.push_back(m);
	}
	try {
		while (r.hasWaitingMessages()) r.getParameter(g);
	} catch (std::exception &) {}
	for (auto &m : msgs) {
		m.getAddress();
		for (size_t i = 0; i < m.getNumArgs(); i++) {
			m.getArgType(i);
			m.getArgTypeName(i);
			try { m.getArgAsString(i); } catch (std::exception &) {}
		}
	}
	return 0;
}
