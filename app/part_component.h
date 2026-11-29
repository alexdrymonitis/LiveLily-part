#ifndef PART_COMPONENT_H
#define PART_COMPONENT_H

#include "juce_canvas.h"
#include "part_app.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <string>

// the window of LiveLily-part: the score of the part (see part_app.h), drawn with LiveLily's JUCE canvas (see juce_canvas.h)
// every frame of a timer, which also reads LiveLily's OSC messages
class PartComponent : public juce::Component, private juce::Timer
{
	public:
		PartComponent(const std::string& resourcesDirectory, int port);
		~PartComponent() override;
		void paint(juce::Graphics& g) override;
		void resized() override;

	private:
		// made before the app, which loads the fonts of the score with it
		JuceCanvas canvas;
		PartApp app;
		bool started = false;
		void timerCallback() override;
		// full screen without the title bar, as LiveLily's desktop app (see LiveLily's MainComponent::toggleFullscreen())
		void setFullscreen(bool fullscreen);
};

#endif
