#include "part_component.h"
#include "color.h"

//--------------------------------------------------------------
PartComponent::PartComponent(const std::string& resourcesDirectory) : canvas(resourcesDirectory)
{
	setSize(1200, 400);
	Canvas::current = &canvas;
	textFont = canvas.loadFont("fonts/LiberationSerif-Regular.ttf", 24);
	startTimerHz(60);
}

//--------------------------------------------------------------
PartComponent::~PartComponent()
{
	stopTimer();
	Canvas::current = nullptr;
}

//--------------------------------------------------------------
void PartComponent::paint(juce::Graphics& g)
{
	canvas.setGraphics(&g);
	// the background of LiveLily's score
	canvas.setColor(Color(216, 216, 216));
	canvas.setFill(true);
	canvas.rect(0, 0, (float)getWidth(), (float)getHeight());
	canvas.setColor(Colors::black);
	textFont->draw("LiveLily-part: waiting for LiveLily", 40, 60);
	canvas.setGraphics(nullptr);
}
