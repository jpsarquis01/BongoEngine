// =====================================================================================
// HELLO WATER - what was added to Bongo Engine for this demo
// =====================================================================================
// The idea: a flat grid becomes moving water. It has waves, sparkles, shows the
// ground under it bent and wobbly (refraction), gets darker where it is deep, and
// has foam where things touch it (shore, rocks, Bongo legs) plus rings around the Bongos.
//
// HOW IT WORKS EACH FRAME (GameState::Render)
//   1. Depth pass: draw everything except the water into a texture that stores
//      "how far is this pixel from the camera" (like the shadow map, but from the camera)
//   2. Scene pass: draw everything except the water into a color texture
//   3. Draw the scene again normally to the screen
//   4. Draw the water last. It reads the two textures from steps 1 and 2.
//
// NEW FILES
//   Assets/Shaders/Water.fx
//       The water shader.
//       Vertex shader: moves the grid with 4 Gerstner waves (sharp tops, wide valleys)
//                      + ripple rings around the Bongos, and calculates the normal.
//       Pixel shader:  scrolling normal map for small ripples, light + sparkles,
//                      Fresnel (more sky color when looking across the water),
//                      refraction (reads the scene texture with wobbly UVs),
//                      deep color (more water = darker blue), foam (shore, crests, rings).
//
//   Assets/Shaders/Depth.fx
//       Tiny shader: writes the distance from the camera as a gray color.
//
//   Framework/Graphics/Inc/WaterEffect.h
//   Framework/Graphics/Src/WaterEffect.cpp
//       The C++ class for the water: loads Water.fx and water_normal.jpg, sends the
//       wave settings, light, camera, Bongo positions, and binds the scene + depth
//       textures. All the ImGui sliders (waves, colors, foam, ripples, View Layer).
//
//   Framework/Graphics/Inc/DepthEffect.h
//   Framework/Graphics/Src/DepthEffect.cpp
//       The C++ class for the depth pass (step 1). Copy of the ShadowEffect idea,
//       but it uses the main camera instead of the light.
//
//   VGP330/09_HelloWater/   (this demo)
//       WinMain.cpp     starts the app (this file)
//       GameState.h/cpp the scene: tilted sandy ground (shore in front, deep in back),
//                       3 rocks, 3 Bongos (one walks in a circle), the water grid,
//                       and the 4 passes above. Sends the Bongo positions to the water.
//       09_HelloWater.vcxproj (+ .filters, .user)  the Visual Studio project
//
// CHANGED FILES (one or two lines each, just to plug the new files in)
//   Framework/Graphics/Inc/Graphics.h           + #include "DepthEffect.h", "WaterEffect.h"
//   Framework/Graphics/Graphics.vcxproj         + the new .h/.cpp files added to the Graphics project
//   Framework/Graphics/Graphics.vcxproj.filters + same, so they show in the Inc/Src folders in VS
//   BongoEngine.sln                             + the 09_HelloWater project added to the solution
//
// Nothing else in the engine was changed. It reuses MeshBuilder::CreatePlane (the grid),
// RenderTarget, BlendState, StandardEffect and the textures in Assets/Textures/water.
// =====================================================================================

#include "GameState.h"

using namespace BongoEngine;

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	AppConfig config;
	config.appName = L"Hello Water";
	config.maxVertexCount = 1000000;

	App& myApp = MainApp();
	myApp.AddState<GameState>("GameState");
	myApp.Run(config);
	return 0;
}
