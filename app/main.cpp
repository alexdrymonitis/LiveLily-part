// LiveLily-part: a window with the part of an instrument (or a few) of LiveLily's score (see part_component.h)
#include "part_component.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace {

class MainWindow : public juce::DocumentWindow
{
	public:
		explicit MainWindow(const std::string& resources)
			: DocumentWindow("LiveLily-part", juce::Colours::black, juce::DocumentWindow::allButtons, false)
		{
			// the window goes on the screen once it has its size and its place (as LiveLily's)
			setUsingNativeTitleBar(true);
			setContentOwned(new PartComponent(resources), true);
			setResizable(true, false);
			centreWithSize(getWidth(), getHeight());
			addToDesktop();
			setVisible(true);
		}
		void closeButtonPressed() override { juce::JUCEApplication::quit(); }
};

class LiveLilyPartApplication : public juce::JUCEApplication
{
	public:
		const juce::String getApplicationName() override { return "LiveLily-part"; }
		const juce::String getApplicationVersion() override { return "0.2"; }
		bool moreThanOneInstanceAllowed() override { return true; }
		// LiveLily's resources, from its sources for now (see CMakeLists.txt)
		void initialise(const juce::String&) override { window = std::make_unique<MainWindow>(LIVELILY_RESOURCES_DIR); }
		void shutdown() override { window.reset(); }

	private:
		std::unique_ptr<MainWindow> window;
};

}

START_JUCE_APPLICATION(LiveLilyPartApplication)
