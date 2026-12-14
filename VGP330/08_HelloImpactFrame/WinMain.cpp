// =====================================================================================
// HELLO IMPACT FRAME - what was added to Bongo Engine for this demo
// =====================================================================================
// The idea: press Space and the frame is redrawn as an anime "hit" frame for ~0.4 s
// (black and white ink, speed lines, red outline, white flash).
// It works like the other effects: a demo (this folder) uses an Effect class,
// and the Effect class runs a shader file (.fx) on the graphics card.
//
// NEW FILES
//   Assets/Shaders/ImpactFrame.fx
//       The shader (the code that runs on the graphics card). One file, 4 modes:
//       0 None      = just show a texture
//       1 Ink       = turns the picture into 2-3 flat tones + ink lines on edges
//       2 Burst     = adds the lines around the hit point (radial, speed, aura, contours)
//                     plus an ink splash and flying blobs
//       3 Composite = colors (palette), outline, white flash, tiny screen shake
//
//   Framework/Graphics/Inc/ImpactFrameEffect.h
//   Framework/Graphics/Src/ImpactFrameEffect.cpp
//       The C++ class that loads ImpactFrame.fx and sends it the settings
//       (mode, time, flash, colors, line style...). Has the ImGui sliders and the
//       7 color presets.
//
//   VGP330/08_HelloImpactFrame/   (this demo)
//       WinMain.cpp     starts the app (this file)
//       GameState.h/cpp the scene (3 Bongos + ground) and the order of the passes:
//                       scene -> mask (Bongos only) -> Ink -> Burst -> Composite to screen.
//                       Also the timer: Space starts it, flash first, then black/white flips.
//       08_HelloImpactFrame.vcxproj (+ .filters, .user)  the Visual Studio project
//
// CHANGED FILES (one or two lines each, just to plug the new files in)
//   Framework/Graphics/Inc/Graphics.h           + #include "ImpactFrameEffect.h"
//   Framework/Graphics/Graphics.vcxproj         + ImpactFrameEffect.h/.cpp added to the Graphics project
//   Framework/Graphics/Graphics.vcxproj.filters + same, so they show in the Inc/Src folders in VS
//   BongoEngine.sln                             + the 08_HelloImpactFrame project added to the solution
//
// Nothing else in the engine was changed. It reuses RenderTarget (draw to a texture),
// MeshBuilder::CreateScreenQuadPX (a rectangle that covers the screen) and StandardEffect.
// =====================================================================================

#include "GameState.h"

using namespace BongoEngine;

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	AppConfig config;
	config.appName = L"Hello Impact Frame";
	config.maxVertexCount = 1000000;

	App& myApp = MainApp();
	myApp.AddState<GameState>("GameState");
	myApp.Run(config);
	return 0;
}
