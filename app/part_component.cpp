#include "part_component.h"

//--------------------------------------------------------------
PartComponent::PartComponent(const std::string& resourcesDirectory, int port) : canvas(resourcesDirectory)
{
	setSize(1200, 400);
	Canvas::current = &canvas;
	app.onFullscreen = [this](bool fullscreen) { setFullscreen(fullscreen); };
	app.onCursor = [this](bool show) { setMouseCursor(show ? juce::MouseCursor::NormalCursor : juce::MouseCursor::NoCursor); };
	app.onQuit = [] { juce::JUCEApplication::quit(); };
	app.setup(getWidth(), getHeight(), port, resourcesDirectory);
	started = true;
	startTimerHz(60);
}

//--------------------------------------------------------------
PartComponent::~PartComponent()
{
	stopTimer();
	Canvas::current = nullptr;
}

//--------------------------------------------------------------
void PartComponent::timerCallback()
{
	app.update();
	repaint();
}

//--------------------------------------------------------------
void PartComponent::paint(juce::Graphics& g)
{
	canvas.setGraphics(&g);
	app.draw();
	canvas.setGraphics(nullptr);
}

//--------------------------------------------------------------
void PartComponent::resized()
{
	if (started) app.windowResized(getWidth(), getHeight());
}

//--------------------------------------------------------------
void PartComponent::setFullscreen(bool fullscreen)
{
	auto* window = dynamic_cast<juce::DocumentWindow*>(getTopLevelComponent());
	if (window == nullptr) return;
	juce::Desktop& desktop = juce::Desktop::getInstance();
	bool isFullscreen = (desktop.getKioskModeComponent() == window);
	if (fullscreen == isFullscreen) return;
	if (fullscreen) {
		window->setUsingNativeTitleBar(false);
		desktop.setKioskModeComponent(window, false);
	}
	else {
		desktop.setKioskModeComponent(nullptr, false);
		window->setUsingNativeTitleBar(true);
	}
}
