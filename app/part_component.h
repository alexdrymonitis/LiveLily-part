#ifndef PART_COMPONENT_H
#define PART_COMPONENT_H

#include "juce_canvas.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <string>

// the window of LiveLily-part: the score of the part, drawn with LiveLily's JUCE canvas (see juce_canvas.h) every frame of a timer
// for now an empty score (see doc/migration_inventory.md, step 4 makes it LiveLily's Session and the score of its Views)
class PartComponent : public juce::Component, private juce::Timer
{
	public:
		explicit PartComponent(const std::string& resourcesDirectory);
		~PartComponent() override;
		void paint(juce::Graphics& g) override;

	private:
		JuceCanvas canvas;
		std::shared_ptr<Font> textFont;
		void timerCallback() override { repaint(); }
};

#endif
