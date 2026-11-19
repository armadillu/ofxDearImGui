#pragma once

#include "imgui.h"
#include "ofEvent.h"
#include <string>

struct GLFWwindow;

class ofxDearImGui {
public:
	struct Settings {
		bool docking = true;
		bool viewports = false;
		std::string iniPath = "imgui.ini"; // Relative to OF's data folder. Empty disables persistence.
	};

	ofxDearImGui() = default;
	~ofxDearImGui();

	bool setup();
	bool setup(const Settings &settings);
	bool begin();
	void end();
	void shutdown();

	// Call after setup and between frames. The size is in logical pixels.
	ImFont *loadFont(const std::string &path, float size, bool makeDefault = false);

private:
	ImGuiContext *context = nullptr;
	GLFWwindow *window = nullptr;
	ofEventListener exitListener;
	std::string iniPath;
	bool frameOpen = false;
};
