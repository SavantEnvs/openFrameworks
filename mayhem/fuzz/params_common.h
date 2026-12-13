#pragma once
#include "ofMain.h"

// A parameter group covering the ofParameter<T>::fromString types.
struct FuzzParams {
	ofParameterGroup g{"g"};
	ofParameter<int> i{"i", 0};
	ofParameter<float> f{"f", 0.f};
	ofParameter<double> d{"d", 0.0};
	ofParameter<bool> b{"b", false};
	ofParameter<std::string> s{"s", ""};
	ofParameter<ofColor> c{"c", ofColor()};
	ofParameter<ofFloatColor> fc{"fc", ofFloatColor()};
	ofParameter<ofShortColor> sc{"sc", ofShortColor()};
	ofParameter<glm::vec2> v2{"v2", glm::vec2()};
	ofParameter<glm::vec3> v3{"v3", glm::vec3()};
	ofParameter<glm::vec4> v4{"v4", glm::vec4()};
	ofParameter<ofRectangle> r{"r", ofRectangle()};
	ofParameterGroup sub{"sub"};
	ofParameter<int> si{"si", 0};
	ofParameter<std::string> ss{"ss", ""};
	FuzzParams() {
		sub.add(si, ss);
		g.add(i, f, d, b, s, c, fc, sc, v2, v3, v4, r, sub);
	}
};
