// =====================================================================================
// HELLO LAVA - what was added to Bongo Engine for this demo
// =====================================================================================
// The idea: a lava pool that is hot where it comes out (left) and cools as it flows
// (right): liquid -> floating rocks -> hardening -> cracked crust -> almost solid.
// Next to the water it turns into black obsidian. Hot parts glow, hot air wobbles.
// One number per pixel, "cool" (0 = hot, 1 = solid), picks which look it gets.
//
// HOW IT WORKS EACH FRAME (GameState::Render)
//   1. Scene + lava into a color texture
//   2. Glow pass: only the glowing lava into a 2nd texture (other objects drawn black)
//   3. Blur the glow with the GaussianBlur from demo 06
//   4. Heat haze pass to the screen: scene + blurred glow, wobbly where it's hot
//
// NEW FILES
//   Assets/Shaders/Lava.fx      the lava shader: flow noise, cool value, the 5 states,
//                               Voronoi crust plates + glowing cracks, obsidian, bubbling
//   Assets/Shaders/HeatHaze.fx  fullscreen pass: adds the glow + wobbles the hot air
//   Assets/Shaders/Noise.fxh    shared noise math (random, smooth noise, Voronoi),
//                               used by Lava.fx and HeatHaze.fx with #include
//   Framework/Graphics/Inc/LavaEffect.h      + Src/LavaEffect.cpp       C++ class for Lava.fx
//   Framework/Graphics/Inc/HeatHazeEffect.h  + Src/HeatHazeEffect.cpp   C++ class for HeatHaze.fx
//   VGP330/10_HelloLava/  (this demo) WinMain.cpp, GameState.h/cpp, 10_HelloLava.vcxproj (+ .filters, .user)
//
// CHANGED FILES (just to plug the new files in)
//   Framework/Graphics/Inc/Graphics.h           + #include "LavaEffect.h", "HeatHazeEffect.h"
//   Framework/Graphics/Graphics.vcxproj         + the new .h/.cpp files
//   Framework/Graphics/Graphics.vcxproj.filters + same, for the VS folders
//   BongoEngine.sln                             + the 10_HelloLava project
// =====================================================================================

#include "GameState.h"

using namespace BongoEngine;

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	AppConfig config;
	config.appName = L"Hello Lava";
	config.maxVertexCount = 1000000;

	App& myApp = MainApp();
	myApp.AddState<GameState>("GameState");
	myApp.Run(config);
	return 0;
}
