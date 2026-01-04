#include "InputManager.hpp"

#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>

InputManager::InputManager(Window& window) : window(window)
{
}

void InputManager::keyCallback(int key, int scancode, int action, int mods) {
	ImGui_ImplGlfw_KeyCallback(window.getGLFWwindow(), key, scancode, action, mods);
	if (!ImGui::GetIO().WantCaptureKeyboard) {
		// Your Stuff
	}
}

//void InputManager::mouseButtonCallback(int button, int action, int mods) override {
//	ImGui_ImplGlfw_MouseButtonCallback(window.getGLFWwindow(), button, action, mods);
//	if (!ImGui::GetIO().WantCaptureMouse) {
//		// Your Stuff
//	}
//}

//void InputManager::cursorPosCallback(double xpos, double ypos) override {
//	ImGui_ImplGlfw_CursorPosCallback(window.getGLFWwindow(), xpos, ypos);
//	if (!ImGui::GetIO().WantCaptureMouse) {
//		// Your Stuff
//	}
//}

//void InputManager::scrollCallback(double xoffset, double yoffset) override {
//	ImGui_ImplGlfw_ScrollCallback(window.getGLFWwindow(), xoffset, yoffset);
//	if (!ImGui::GetIO().WantCaptureMouse) {
//		// Your Stuff
//	}
//}

//void InputManager::windowSizeCallback(int width, int height) override {
//	CallbackInterface::windowSizeCallback(width, height);
//}