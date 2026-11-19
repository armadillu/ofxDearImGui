#include "ofApp.h"

#include <algorithm>

void ofApp::setup() {
	ofxDearImGui::Settings settings;
	settings.viewports = true;
	if (gui.setup(settings)) {
		headingFont = gui.loadFont("fonts/Rubik-Bold.ttf", 44);
	}
}

void ofApp::draw() {
	ofBackground(32);
	ofSetColor(80, 160, 220);
	ofDrawCircle(ofGetWidth() * 0.5f, ofGetHeight() * 0.5f,
		(0.15f + radius * 0.1f) * std::min(ofGetWidth(), ofGetHeight()));

	if (!gui.begin()) return;
	ImGui::DockSpaceOverViewport(0, nullptr, ImGuiDockNodeFlags_PassthruCentralNode);
	const auto workPos = ImGui::GetMainViewport()->WorkPos;
	ImGui::SetNextWindowPos(ImVec2(workPos.x + 24, workPos.y + 24), ImGuiCond_FirstUseEver);
	if (ImGui::Begin("Controls")) {
		if (headingFont) ImGui::PushFont(headingFont, 22);
		ImGui::TextUnformatted("Drawing controls");
		if (headingFont) ImGui::PopFont();
		ImGui::SliderFloat("Radius", &radius, 0, 1);
		ImGui::Checkbox("Show ImGui demo", &showDemo);
		ImGui::TextUnformatted("Drag this panel outside to detach it.");
	}
	ImGui::End();
	if (showDemo) ImGui::ShowDemoWindow(&showDemo);
	gui.end();
}
