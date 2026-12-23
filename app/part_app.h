#ifndef PART_APP_H
#define PART_APP_H

#include "audio.h"
#include "frontend.h"
#include "osc.h"
#include "part_clock.h"
#include "session.h"
#include "views.h"
#include <atomic>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>
#include <map>
#include <memory>
#include <string>
#include <vector>

// LiveLily Part: LiveLily's own Session (its parser and instruments) and the score of its Views, with only the instruments LiveLily sends it
// (with \instname.sendto host port), drawn in the whole window in horizontal view, from the OSC messages of LiveLily (see doc/migration_inventory.md)
// a bar comes as /bar name index, the lines that belong to all its instruments (\time, \tempo, \beatat), the line of each instrument
// of the part, and /bar 0, and is parsed as its text, \bar name { ... }, as LiveLily parses it
class PartApp : public FrontendHost, public AudioCallback
{
	public:
		// stops the audio, whose thread calls the app
		~PartApp() override;
		// the port LiveLily sends to by default (see \instname.sendto)
		static constexpr int defaultPort = 9000;

		// the window's size, the port to listen to, and the directory of LiveLily's resources (the fonts of the score)
		// with the canvas set (see canvas.h), as the score loads its fonts with it
		void setup(int width, int height, int port, const std::string& resources);
		// the OSC messages of LiveLily, in every frame
		void update();
		void draw();
		void windowResized(int width, int height);

		// what LiveLily asks of the window (/fullscreen, /cursor, /exit)
		std::function<void(bool)> onFullscreen;
		std::function<void(bool)> onCursor;
		std::function<void()> onQuit;

		// FrontendHost: the score's are the score's (see Views), and the editor's do nothing, as a part has no panes
		void notePlaying(int, int, int, bool) override {}
		void restPlaying(int, int, int) override {}
		void nothingPlaying(int) override {}
		void setLineMessage(int pane, int line, int errorCode, const std::string& text, const std::string& boundFunction) override;
		void clearLineMessage(int, int, const std::string&) override {}
		void showMouseCursor(bool show) override { if (onCursor) onCursor(show); }
		float frameRate() override { return 60; }
		void setFrameRate(int) override {}
		// a part has no oscilloscope, so its range is kept, and does nothing (see \scope.range)
		void setScopeRange(float range) override { scopeRangeValue = range; }
		float scopeRange() override { return scopeRangeValue; }
		float scopeRangeValue = 1;
		void setPaneLanguage(int, int) override {}
		bool openHelp(int, const std::string&, int) override { return false; }
		void setEditorOption(int, const std::string&, const std::string&) override {}
		void setPaneActive(int, bool) override {}
		void sendKeysTo(int, const std::string&, int) override {}
		void sendLinesTo(int, const std::string&, int) override {}
		int tabSize(int) override { return 4; }
		void connectLineToBar(int, int, int, int) override {}
		std::string scoreViewCommand(const std::vector<std::string>& methodAndArgs) override { return views.scoreViewCommand(methodAndArgs); }
		void setScoreNotes(int bar) override { views.setScoreNotes(bar); }
		void setNotePositions(int bar) override { views.setNotePositions(bar); }
		void setNotePositions(int bar, int numBars) override { views.setNotePositions(bar, numBars); }
		void calculateStaffPositions(int bar, bool windowChanged) override { views.calculateStaffPositions(bar, windowChanged); }
		void scoreMustUpdate() override { views.mustUpdateScore = true; }
		void instrumentCreated(int instNdx) override { views.instrumentCreated(instNdx); }
		void instrumentRemoved(int instNdx) override { views.instrumentRemoved(instNdx); }
		void instrumentsCleared() override {}
		void layoutInstrumentBar(int instNdx, int bar) override { views.layoutInstrumentBar(instNdx, bar); }
		std::pair<int, int> mousePosition() override { return {0, 0}; }
		void setPaneFromOsc(int, const std::string&) override {}
		void storeEditorNoteSpans(int, int, int, int) override {}
		bool scoreShown() override { return views.scoreShown(); }
		void sequencerStarted(float beatStepsPerMs, uint64_t beatRampStart) override { views.sequencerStarted(beatStepsPerMs, beatRampStart); }
		void beat(uint64_t timeStamp, float stepsPerMs, uint64_t rampStart) override { views.beat(timeStamp, stepsPerMs, rampStart); }
		void barStarted(uint64_t timeStamp) override { views.barStarted(timeStamp); }
		void loopChanged() override { views.loopChanged(); }
		void setPythonTyping(bool) override {}

		// AudioCallback: the click track, which plays through the audio of the part's session (see \instname.clicktrack in LiveLily)
		void onAudioIn(const float*, int, int) override {}
		void onAudioOut(float* out, int numFrames, int numChannels, int sampleRate) override;

	private:
		Session session;
		// what the views read of the front end (see Views), as LiveLily's desktop app has them (its brightness makes the white of the score grey)
		float brightnessCoeff = 0.85f;
		int lineWidth = 2;
		float oneCharacterWidth = 11;
		float cursorHeight = 22;
		bool exiting = false;
		// the score fills the window, as there are no panes (see Views)
		Views views{session, nullptr, brightnessCoeff, lineWidth, oneCharacterWidth, cursorHeight, exiting};

		// the messages of LiveLily, read by a thread of their own every millisecond, with the time they arrive at
		// (the clock matches the beats with them, which reading them once a frame would make up to a frame late)
		std::shared_ptr<OscReceiver> receiver;
		std::thread receiverThread;
		std::atomic<bool> receiving{false};
		std::mutex arrivedMutex;
		std::deque<std::pair<OscMessage, uint64_t>> arrived;
		void receive();
		// a message, with the time it arrived at, in microseconds (see Clock::micros())
		void handle(const OscMessage& m, uint64_t arrivalUs);
		// parses lines as LiveLily runs them in a pane, numbered from 0
		void parse(const std::vector<std::string>& lines);

		// the bar that comes (/bar name index ... /bar 0): its name, and its lines
		std::string pendingBar;
		std::vector<std::string> pendingLines;
		// the clef of an instrument in the bar that comes, by its name, which LiveLily sends before the bar (/clef), and leaves out
		// of the line of the instrument, so it is written in it again (e.g. \violin \clef alto c'4 ...)
		std::map<std::string, int> pendingClefs;
		// the names of LiveLily's bars and loops by their indexes in LiveLily, which /loop and /loopndx refer to
		// (a bar is a loop of itself, with the same index)
		std::map<int, std::string> loopNames;
		// the instruments of the part, by their names
		std::vector<std::string> instruments;
		// a line of LiveLily that LiveLily asks the part to run in its session (/command line port, see Session::askPart() in LiveLily)
		// e.g. \clicktrack on, or \listaudiodev, whose note, warning, or error is the answer, sent to the port of LiveLily it gives
		void runCommand(const OscMessage& m);
		// while a command runs, its message (see setLineMessage()), the one of the highest level, 0 for none
		bool collecting = false;
		int collectedCode = 0;
		std::string collectedText;
		// the local index of a loop of LiveLily (see loopNames), or -1
		int localLoop(int livelilyIndex);
		// the beats left before the sequencer starts, shown above the score (/countdown), 0 for none (/nocountdown)
		int countdown = 0;
		// what LiveLily plays, as its messages tell it: the loop (/loopndx), the bar in it (/thisloopndx), and the countdown left (/countdown)
		// which the score shows, unless the clock shows the beat
		int playingLoop = 0;
		int playingBar = 0;
		int countdownLeft = 0;
		// the clock of the click track (see part_clock.h), which also shows the beat in the score while the click track is on
		// so that the score of the performer follows what they hear
		PartClock clock{session.sharedData};
		static constexpr uint64_t clickLookaheadUs = 50000;
		bool clockShowsBeat();
		void showPlayingLoop();
		void showBeat(const PartClock::Beat& beat);
		std::shared_ptr<Font> countdownFont;
};

#endif
