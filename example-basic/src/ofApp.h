#pragma once

#include "ofMain.h"
#include "ofxDearImGui.h"

class ofApp : public ofBaseApp {
public:
	void setup() override;
	void draw() override;

private:
	ofxDearImGui gui;
	ImFont *headingFont = nullptr;
	float radius = 0.5f;
	bool showDemo = false;
};
