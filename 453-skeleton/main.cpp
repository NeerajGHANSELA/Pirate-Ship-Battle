#include "game/Game.hpp"
#include "Log.h"

#include <GLFW/glfw3.h>

int main()
{
	Log::debug("Starting main");
	glfwInit();
	{
		Game game{};
		game.Run();
	}
	glfwTerminate();
	return 0;
}
