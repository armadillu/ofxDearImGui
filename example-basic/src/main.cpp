#include "ofApp.h"
#include "ofAppGLFWWindow.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

int main() {
	constexpr int width = 1024;
	constexpr int height = 640;
	ofGLFWWindowSettings settings;
	settings.setGLVersion(3, 2);
	settings.setSize(width, height);
	settings.title = "ofxDearImGui example";
	auto window = std::dynamic_pointer_cast<ofAppGLFWWindow>(ofCreateWindow(settings));
	if (!window) return 1;

	// GLFW takes logical screen coordinates, even when OF uses framebuffer pixels.
	glfwSetWindowSize(window->getGLFWWindow(), width, height);
	ofRunApp(window, std::make_shared<ofApp>());
	return ofRunMainLoop();
}
