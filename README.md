# ofxDearImGui

A small openFrameworks addon for Dear ImGui on desktop GLFW with OpenGL 3.2 or newer. It bundles Dear ImGui's docking build and both backends. The app writes widgets directly with the `ImGui::` API.

## Install

Copy the whole `ofxDearImGui` folder into your openFrameworks `addons` folder, then select **ofxDearImGui** in Project Generator and generate or update your project. For a make-based project, add `ofxDearImGui` to `addons.make`. In this workspace, apps under `Projects/` or `Sketches/` can use `../../ExternalAddons/ofxDearImGui` in `addons.make`.

Use one copy of Dear ImGui per executable. If you're migrating an app that uses `ofxImGui` or compiles its own ImGui sources, remove those sources from the project when adding this addon.

## Use

Create the OF window with `ofGLFWWindowSettings` and `settings.setGLVersion(3, 2)` (or newer). Keep an `ofxDearImGui` member in your app and call `setup()` from the app's `setup()`. Draw ImGui on the main window after drawing your OF scene and ending any active FBO passes.

```cpp
#include "ofxDearImGui.h"

// ofApp members
ofxDearImGui gui;
float amount = 0.5f;

void ofApp::setup() {
    ofxDearImGui::Settings settings;
    settings.viewports = true; // Optional. Allows panels to detach into native windows.
    if (gui.setup(settings)) {
        gui.loadFont("fonts/Inter-Regular.ttf", 16, true); // Optional default font.
    }
}

void ofApp::draw() {
    // Draw your OF scene first.
    if (!gui.begin()) return;

    ImGui::DockSpaceOverViewport(0, nullptr, ImGuiDockNodeFlags_PassthruCentralNode);
    if (ImGui::Begin("Controls")) {
        ImGui::SliderFloat("Amount", &amount, 0.0f, 1.0f);
    }
    ImGui::End();

    gui.end();
}
```

- **Fonts and Retina.** `loadFont()` takes a TTF or OTF path in `bin/data` (or an absolute path) and a logical pixel size. Call it between frames. The built-in vector font is available immediately, including when a file is missing. Use the returned `ImFont*` with `ImGui::PushFont(font, size)` and `PopFont()` for a secondary font. Glyphs render at each viewport's framebuffer density. Use logical sizes in ImGui even when OF reports framebuffer pixels.
- **Docking and windows.** Docking is on by default. Use `DockSpaceOverViewport()` for a dockspace over the main window. Enable `settings.viewports` to drag panels out as native windows. This uses one OF host window and one ImGui context. On Wayland, use docking within the main window. [Dear ImGui multi-viewports](https://github.com/ocornut/imgui/wiki/Multi-Viewports)
- **Input and layout.** The GLFW backend chains OF's input callbacks. When your app handles the same input, use `ImGui::GetIO().WantCaptureMouse` and `WantCaptureKeyboard` to decide when to act on it. Layout is saved to `bin/data/imgui.ini` by default. Set `settings.iniPath` to another writable path or clear it to disable saving.
- **Cleanup.** The addon shuts down on the host window's OF exit event. If you manage the window lifetime directly, call `gui.shutdown()` before destroying its GLFW window. Keep setup, drawing and shutdown on the window thread.

## Example

Generate `example-basic` with Project Generator for your desktop platform. Its `addons.make` points at the containing addon, so keep the example inside the addon folder. The example draws an OF scene behind a dockspace and loads a bundled Rubik font for its heading. Drag the Controls panel outside the main window to try native viewports.

The wrapper is adapted from `ofxRemoteUI/ImguiClient`. The vendored Dear ImGui 1.93.1 WIP snapshot comes from that client, based on [upstream docking commit 5c7c293](https://github.com/ocornut/imgui/tree/5c7c293a66d7a659d4e6a1abdf18291ce004c07e) and including its GLFW scroll smoothing adjustment. See [Dear ImGui's license](src/imgui/LICENSE.txt), the [wrapper license](LICENSE), and the [example font license](example-basic/bin/data/fonts/OFL-Rubik.txt).
