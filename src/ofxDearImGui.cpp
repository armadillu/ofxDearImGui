#include "ofxDearImGui.h"

#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "ofAppGLFWWindow.h"
#include "ofAppRunner.h"
#include "ofFileUtils.h"
#include "ofLog.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace {
// A display can briefly report invalid work bounds during hotplug.
void sanitizeMonitors(GLFWwindow *window) {
	auto &monitors = ImGui::GetPlatformIO().Monitors;
	if (monitors.empty()) {
		int x, y, width, height;
		glfwGetWindowPos(window, &x, &y);
		glfwGetWindowSize(window, &width, &height);
		ImGuiPlatformMonitor monitor;
		monitor.MainPos = monitor.WorkPos = ImVec2(x, y);
		monitor.MainSize = monitor.WorkSize = ImVec2(std::max(width, 1), std::max(height, 1));
		monitors.push_back(monitor);
	}

	for (auto &monitor : monitors) {
		const auto &pos = monitor.MainPos;
		const auto &size = monitor.MainSize;
		const auto &work = monitor.WorkPos;
		const auto &workSize = monitor.WorkSize;
		if (!(std::isfinite(work.x) && std::isfinite(work.y) &&
			workSize.x > 0 && workSize.y > 0 &&
			work.x >= pos.x && work.y >= pos.y &&
			work.x + workSize.x <= pos.x + size.x &&
			work.y + workSize.y <= pos.y + size.y)) {
			monitor.WorkPos = pos;
			monitor.WorkSize = size;
		}
		if (!(monitor.DpiScale > 0 && monitor.DpiScale < 99)) {
			monitor.DpiScale = 1;
		}
	}
}
}

ofxDearImGui::~ofxDearImGui() {
	shutdown();
}

bool ofxDearImGui::setup() {
	return setup(Settings{});
}

bool ofxDearImGui::setup(const Settings &settings) {
	if (context) return true;

	auto *host = dynamic_cast<ofAppGLFWWindow *>(ofGetWindowPtr());
	auto *handle = host ? host->getGLFWWindow() : nullptr;
	if (!handle || glfwGetCurrentContext() != handle ||
		glfwGetWindowAttrib(handle, GLFW_CLIENT_API) != GLFW_OPENGL_API) {
		ofLogError("ofxDearImGui") << "Setup requires a current desktop GLFW/OpenGL window.";
		return false;
	}
	const int major = glfwGetWindowAttrib(handle, GLFW_CONTEXT_VERSION_MAJOR);
	const int minor = glfwGetWindowAttrib(handle, GLFW_CONTEXT_VERSION_MINOR);
	if (major < 3 || (major == 3 && minor < 2)) {
		ofLogError("ofxDearImGui") << "Request OpenGL 3.2 or newer in ofGLFWWindowSettings.";
		return false;
	}
	if (ImGui::GetCurrentContext()) {
		ofLogError("ofxDearImGui") << "A Dear ImGui context already exists.";
		return false;
	}

	IMGUI_CHECKVERSION();
	auto *newContext = ImGui::CreateContext();
	auto &io = ImGui::GetIO();
	if (settings.docking) io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	// GLFW supplies framebuffer density separately from the monitor's UI scale.
	io.ConfigDpiScaleFonts = true;

	if (!ImGui_ImplGlfw_InitForOpenGL(handle, true)) {
		ImGui::DestroyContext(newContext);
		return false;
	}
	if (!ImGui_ImplOpenGL3_Init()) {
		ImGui_ImplGlfw_Shutdown();
		ImGui::DestroyContext(newContext);
		return false;
	}

	if (settings.viewports) {
		const auto required = ImGuiBackendFlags_PlatformHasViewports | ImGuiBackendFlags_RendererHasViewports;
		if ((io.BackendFlags & required) == required) {
			io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
			io.ConfigDpiScaleViewports = true;
			ImGui::GetStyle().WindowRounding = 0;
			ImGui::GetStyle().Colors[ImGuiCol_WindowBg].w = 1;
		} else {
			ofLogWarning("ofxDearImGui") << "The current backend does not support native ImGui viewports.";
		}
	}

	iniPath = settings.iniPath.empty() ? "" : ofToDataPath(settings.iniPath, true);
	io.IniFilename = iniPath.empty() ? nullptr : iniPath.c_str();
	io.FontDefault = io.Fonts->AddFontDefaultVector();
	context = newContext;
	window = handle;
	exitListener = host->events().exit.newListener([this](ofEventArgs &) { shutdown(); });
	return true;
}

ImFont *ofxDearImGui::loadFont(const std::string &path, float size, bool makeDefault) {
	if (!context || frameOpen || !std::isfinite(size) || size <= 0) return nullptr;

	const auto data = ofBufferFromFile(path, true);
	if (data.size() <= 100 || data.size() > std::numeric_limits<int>::max()) {
		ofLogWarning("ofxDearImGui") << "Could not read font " << path;
		return nullptr;
	}

	ImGui::SetCurrentContext(context);
	ImFontConfig config;
	const auto name = ofFilePath::getFileName(path);
	std::strncpy(config.Name, name.c_str(), sizeof(config.Name) - 1);
	void *bytes = IM_ALLOC(data.size());
	std::memcpy(bytes, data.getData(), data.size());
	auto &io = ImGui::GetIO();
	auto *font = io.Fonts->AddFontFromMemoryTTF(bytes, static_cast<int>(data.size()), size, &config);
	if (font && makeDefault) {
		io.FontDefault = font;
		ImGui::GetStyle().FontSizeBase = size;
	}
	return font;
}

bool ofxDearImGui::begin() {
	if (!context || frameOpen || glfwGetCurrentContext() != window) return false;

	ImGui::SetCurrentContext(context);
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	sanitizeMonitors(window);
	ImGui::NewFrame();
	frameOpen = true;
	return true;
}

void ofxDearImGui::end() {
	if (!frameOpen) return;

	ImGui::SetCurrentContext(context);
	ImGui::Render();
	frameOpen = false;

	auto *previousWindow = glfwGetCurrentContext();
	if (previousWindow != window) glfwMakeContextCurrent(window);
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
	if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
		ImGui::UpdatePlatformWindows();
		ImGui::RenderPlatformWindowsDefault();
	}
	if (glfwGetCurrentContext() != previousWindow) glfwMakeContextCurrent(previousWindow);
}

void ofxDearImGui::shutdown() {
	if (!context) return;

	auto *previousContext = ImGui::GetCurrentContext();
	auto *previousWindow = glfwGetCurrentContext();
	ImGui::SetCurrentContext(context);
	if (previousWindow != window) glfwMakeContextCurrent(window);
	if (frameOpen) ImGui::EndFrame();

	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext(context);
	if (previousContext != context) ImGui::SetCurrentContext(previousContext);
	if (glfwGetCurrentContext() != previousWindow) glfwMakeContextCurrent(previousWindow);

	frameOpen = false;
	context = nullptr;
	window = nullptr;
	exitListener.unsubscribe();
}
