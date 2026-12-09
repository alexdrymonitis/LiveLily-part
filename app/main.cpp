// LiveLily-part: a window with the part of an instrument (or a few) of LiveLily's score (see part_component.h)
#include "part_component.h"
#include "paths.h"
#include <BinaryData.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace {

class MainWindow : public juce::DocumentWindow
{
	public:
		MainWindow(const std::string& resources, int port)
			: DocumentWindow("LiveLily-part", juce::Colours::black, juce::DocumentWindow::allButtons, false)
		{
			// the window goes on the screen once it has its size and its place (as LiveLily's)
			setUsingNativeTitleBar(true);
			// the logo of LiveLily-part, as the icon of the window (see CMakeLists.txt)
			setIcon(juce::ImageCache::getFromMemory(BinaryData::livelily_part_logo_png, BinaryData::livelily_part_logo_pngSize));
			setContentOwned(new PartComponent(resources, port), true);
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
		// the fonts it draws with, found from the program's path (see CMakeLists.txt, and LiveLily's src/paths.h), and the port to listen to
		// LiveLily's default, or the one given with --port (e.g. livelily_part --port 9001, for a second part on the same computer)
		void initialise(const juce::String&) override
		{
			std::filesystem::path executable = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getFullPathName().toStdString();
			std::string resources = Paths::resources(executable).string();
			int port = PartApp::defaultPort;
			juce::StringArray args = getCommandLineParameterArray();
			for (int i = 0; i + 1 < args.size(); i++) {
				if (args[i] == "--port") port = args[i + 1].getIntValue();
			}
			window = std::make_unique<MainWindow>(resources, port);
		}
		void shutdown() override { window.reset(); }

	private:
		std::unique_ptr<MainWindow> window;
};

}

START_JUCE_APPLICATION(LiveLilyPartApplication)
