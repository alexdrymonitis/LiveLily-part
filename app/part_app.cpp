#include "part_app.h"
#include "canvas.h"
#include "clock.h"
#include "color.h"
#include <algorithm>
#include <cmath>
#include <iostream>

namespace {

// a boolean argument of an OSC message, as LiveLily sends it (true or false), or as a number
bool argBool(const OscMessage& m, size_t index)
{
	switch (m.getArgType(index)) {
		case OscArgType::True: return true;
		case OscArgType::False: return false;
		case OscArgType::Int32: return m.getArgAsInt32(index) != 0;
		case OscArgType::Float: return m.getArgAsFloat(index) != 0;
		default: return false;
	}
}

float argFloat(const OscMessage& m, size_t index)
{
	if (m.getArgType(index) == OscArgType::Int32) return (float)m.getArgAsInt32(index);
	if (m.getArgType(index) == OscArgType::Float) return m.getArgAsFloat(index);
	return 0;
}

// a name as LiveLily sends it (e.g. \violin), without its backslash
std::string withoutBackslash(const std::string& name)
{
	return (!name.empty() && name[0] == '\\' ? name.substr(1) : name);
}

}

//--------------------------------------------------------------
PartApp::~PartApp()
{
	receiving = false;
	if (receiverThread.joinable()) receiverThread.join();
	exiting = true;
	if (session.soundStreamSet) session.audioStream->close();
}

//--------------------------------------------------------------
void PartApp::onAudioOut(float* out, int numFrames, int numChannels, int sampleRate)
{
	std::fill(out, out + (size_t)numFrames * numChannels, 0.0f);
	if (!exiting) session.sharedData.clickTrack.process(out, numFrames, numChannels, sampleRate);
}

//--------------------------------------------------------------
void PartApp::setup(int width, int height, int port, const std::string& resources)
{
	session.frontend = this;
	session.audioCallback = this;
	session.dataDirectory = resources;
	session.searchPaths = {resources};
	session.setup(Colors::black);
	Canvas::current->lineWidth = lineWidth;
	views.setWindow(width, height);
	views.setup();
	// the score, in horizontal view, in the whole window, with four bars (as the openFrameworks LiveLily-part showed it)
	views.setShowScore(0);
	views.scoreViewCommand({"numbars", "4"});
	views.swapScorePosition(1);
	// the beat, shown as a pulse over the bar that plays (as the openFrameworks LiveLily-part showed it)
	views.view.beatAnimate = true;
	views.view.beatVizType = 2;
	// and red while the line of bars that ends the score plays, after \score.finish, as the openFrameworks LiveLily-part showed it
	views.redPulseAtScoreEnd = true;
	countdownFont = Canvas::current->loadFont("fonts/LiberationSerif-Regular.ttf", 40);
	receiver = makeOscReceiver();
	if (!receiver->setup(port)) {
		std::cerr << "LiveLily Part: can't listen to port " << port << std::endl;
		return;
	}
	receiving = true;
	receiverThread = std::thread([this] { receive(); });
}

//--------------------------------------------------------------
void PartApp::receive()
{
	OscMessage m;
	while (receiving) {
		while (receiver->hasWaitingMessages()) {
			if (!receiver->getNextMessage(m)) break;
			std::lock_guard<std::mutex> lock(arrivedMutex);
			arrived.push_back({m, Clock::micros()});
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
}

//--------------------------------------------------------------
void PartApp::update()
{
	std::deque<std::pair<OscMessage, uint64_t>> messages;
	{
		std::lock_guard<std::mutex> lock(arrivedMutex);
		messages.swap(arrived);
	}
	for (const auto& message : messages) handle(message.first, message.second);
	// the clock clicks a while before a beat (it is scheduled sample-accurately, see ClickTrack), and shows it when it comes
	// with the click track on, and stops with it, which leaves the score to LiveLily's messages again
	if (session.sharedData.clickTrack.isOn()) {
		clock.advance(Clock::micros(), clickLookaheadUs,
				[this](const PartClock::Beat& beat) {
					if (beat.pulse) session.sharedData.clickTrack.trigger(beat.meterBeat == 0, beat.timeUs);
				},
				[this](const PartClock::Beat& beat) { showBeat(beat); });
	}
	else if (clock.isRunning()) {
		clock.stop();
		showPlayingLoop();
		session.sharedData.thisBarIndex = playingBar;
		countdown = countdownLeft;
	}
}

//--------------------------------------------------------------
bool PartApp::clockShowsBeat()
{
	return session.sharedData.clickTrack.isOn() && clock.isRunning();
}

//--------------------------------------------------------------
void PartApp::showPlayingLoop()
{
	SharedData& data = session.sharedData;
	if (data.loopIndex == playingLoop) return;
	data.loopIndex = data.tempLoopIndex = playingLoop;
	data.thisBarIndex = (unsigned)playingBar;
	views.loopChanged();
}

//--------------------------------------------------------------
void PartApp::showBeat(const PartClock::Beat& beat)
{
	SharedData& data = session.sharedData;
	if (beat.meterBeat < 0) {
		// a beat of the countdown, with the beats left shown as LiveLily sends them (/countdown)
		data.beatCounter = -1;
		countdown = beat.countdownLeft + 1;
	}
	else {
		countdown = 0;
		if (beat.loop != data.loopIndex) {
			data.loopIndex = data.tempLoopIndex = beat.loop;
			views.loopChanged();
		}
		data.thisBarIndex = (unsigned)beat.barInLoop;
		data.beatCounter = beat.meterBeat;
	}
	if (beat.pulse) {
		// the pulse of the beat, as LiveLily's sequencer gives it (see Sequencer::sendBeatVizInfo())
		auto loop = data.loopData.find(beat.loop);
		int bar = (loop != data.loopData.end() && !loop->second.empty() ? loop->second[(size_t)std::min(beat.barInLoop, (int)loop->second.size() - 1)] : 0);
		// at the rate LiveLily plays the score at (see PartClock::setRate())
		double tempoMs = (data.tempoMs.count(bar) ? data.tempoMs[bar] : 500.0) / clock.getRate();
		views.beat(Clock::millis(), (float)BEATVIZBRIGHTNESS / ((float)tempoMs / 4.0f), (uint64_t)(tempoMs / 4.0));
	}
}

//--------------------------------------------------------------
void PartApp::draw()
{
	// the brightness the score draws at (see /brightness), as LiveLily's app gives it to the canvas
	Canvas::current->brightness = brightnessCoeff;
	views.drawScore();
	// the countdown, above the start of the staves
	if (countdown > 0) {
		Canvas::current->setColor(Colors::black);
		countdownFont->draw(std::to_string(countdown), views.scoreXStartPnt + views.scoreXOffset,
				views.view.yStartPnts[1] - (views.view.staffLinesDist * 3));
	}
}

//--------------------------------------------------------------
int PartApp::localLoop(int livelilyIndex)
{
	auto name = loopNames.find(livelilyIndex);
	if (name == loopNames.end()) return -1;
	auto local = session.sharedData.loopsIndexes.find("\\" + name->second);
	return (local != session.sharedData.loopsIndexes.end() ? local->second : -1);
}

//--------------------------------------------------------------
void PartApp::windowResized(int width, int height)
{
	ViewState& view = views.view;
	view.screenWidth = width;
	view.screenHeight = height;
	view.middleOfScreenX = width / 2;
	view.middleOfScreenY = height / 2;
	view.staffWidth = width;
	// the score fills the window again (see Views::swapScorePosition()), and is laid out for its size
	views.resetScoreYOffset();
	views.setScoreSizes();
	views.calculateStaffPositions(session.getLastBarIndex(), true);
}

//--------------------------------------------------------------
void PartApp::setLineMessage(int, int line, int errorCode, const std::string& text, const std::string&)
{
	// the answer to a command of LiveLily (see runCommand())
	if (collecting) {
		if (errorCode >= collectedCode) {
			collectedCode = errorCode;
			collectedText = text;
		}
		return;
	}
	// a part has no panes to show the messages of the lines in, so its warnings and errors go to the error stream
	if (errorCode >= 2) std::cerr << "LiveLily Part: " << (errorCode == 3 ? "error" : "warning") << " in line " << (line + 1) << ": " << text << std::endl;
}

//--------------------------------------------------------------
void PartApp::parse(const std::vector<std::string>& lines)
{
	// the parser shows a bar or a loop it defines when its own sequencer doesn't run, and the part's never does
	// but the loop the part shows is the one LiveLily plays (see /loopndx, and the beats), so it stays as it was
	// (a bar defined while LiveLily plays a longer loop showed a loop shorter than the place of the bar that plays, so nothing)
	// unless the part shows no loop yet, which then is the first one it gets
	SharedData& data = session.sharedData;
	bool showsLoop = (data.loopData.find(data.loopIndex) != data.loopData.end());
	int loopIndex = data.loopIndex, tempLoopIndex = data.tempLoopIndex;
	unsigned thisBarIndex = data.thisBarIndex;
	std::vector<std::pair<int, std::string>> numbered;
	for (size_t i = 0; i < lines.size(); i++) numbered.push_back({(int)i, lines[i]});
	session.parseLines(numbered, (int)lines.size(), false);
	if (showsLoop) {
		data.loopIndex = loopIndex;
		data.tempLoopIndex = tempLoopIndex;
		data.thisBarIndex = thisBarIndex;
	}
}

//--------------------------------------------------------------
void PartApp::runCommand(const OscMessage& m)
{
	collecting = true;
	collectedCode = 0;
	collectedText.clear();
	parse({m.getArgAsString(0)});
	collecting = false;
	std::shared_ptr<OscSender> answer = makeOscSender();
	if (!answer->setup(m.getRemoteHost(), m.getArgAsInt32(1))) return;
	OscMessage reply;
	reply.setAddress("/reply");
	reply.addIntArg(collectedCode);
	reply.addStringArg(collectedText);
	answer->send(reply);
}

//--------------------------------------------------------------
void PartApp::handle(const OscMessage& m, uint64_t arrivalUs)
{
	const std::string& address = m.getAddress();
	size_t numArgs = m.getNumArgs();
	if (address == "/initinst" && numArgs > 1) {
		// an instrument of the part (/initinst index name), the first one starting the session's instruments
		std::string name = withoutBackslash(m.getArgAsString(1));
		for (const std::string& existing : instruments) {
			if (existing == name) return;
		}
		parse({(instruments.empty() ? "\\insts.init " : "\\insts.add ") + name});
		instruments.push_back(name);
	}
	else if (address == "/bar" && numArgs > 0) {
		if (m.getArgType(0) == OscArgType::String) {
			// a bar starts (/bar name index)
			pendingBar = withoutBackslash(m.getArgAsString(0));
			pendingLines.clear();
			if (numArgs > 1 && m.getArgType(1) == OscArgType::Int32) loopNames[m.getArgAsInt32(1)] = pendingBar;
		}
		else if (!pendingBar.empty()) {
			// the bar ends (/bar 0), and is parsed as its text
			std::vector<std::string> lines = {"\\bar " + pendingBar + " {"};
			// indented as the editor indents them, with spaces
			for (const std::string& line : pendingLines) lines.push_back("    " + line);
			lines.push_back("}");
			parse(lines);
			pendingBar.clear();
			pendingLines.clear();
			pendingClefs.clear();
		}
	}
	else if (address == "/line" && numArgs > 0 && !pendingBar.empty()) {
		// a line of the bar: of all its instruments (e.g. \time 3/4), or of an instrument of the part, with its clef, if it changes
		std::string line = m.getArgAsString(0);
		size_t nameEnd = line.find_first_of(" \t");
		std::string name = withoutBackslash(line.substr(0, nameEnd));
		auto clef = pendingClefs.find(name);
		if (clef != pendingClefs.end() && nameEnd != std::string::npos) {
			static const char* clefNames[] = {"treble", "bass", "alto", "perc"};
			if (clef->second >= 0 && clef->second < 4) line.insert(nameEnd, std::string(" \\clef ") + clefNames[clef->second]);
		}
		pendingLines.push_back(line);
	}
	else if (address == "/clef" && numArgs > 1) {
		pendingClefs[withoutBackslash(m.getArgAsString(0))] = m.getArgAsInt32(1);
	}
	else if (address == "/loop" && numArgs > 1) {
		// a loop (/loop name index bars...), by the names of its bars
		std::string name = withoutBackslash(m.getArgAsString(0));
		loopNames[m.getArgAsInt32(1)] = name;
		std::string line = "\\loop " + name + " {";
		for (size_t i = 2; i < numArgs; i++) {
			auto bar = loopNames.find(m.getArgAsInt32(i));
			if (bar == loopNames.end()) {
				std::cerr << "LiveLily Part: loop " << name << " has a bar that hasn't come" << std::endl;
				return;
			}
			line += " \\" + bar->second;
		}
		parse({line + " }"});
	}
	else if (address == "/loopndx" && numArgs > 0) {
		// the loop that plays: the one called while LiveLily is idle, or the one that comes, once it starts
		// once (LiveLily may send it more than once), and shown, unless the clock shows the beat (see clockShowsBeat())
		int local = localLoop(m.getArgAsInt32(0));
		if (local < 0 || local == playingLoop) return;
		playingLoop = local;
		playingBar = 0;
		if (!clockShowsBeat()) showPlayingLoop();
	}
	else if (address == "/update" && numArgs > 0) {
		// a loop is called while LiveLily plays, which the score shows before it starts
		int local = localLoop(m.getArgAsInt32(0));
		if (local < 0) return;
		session.sharedData.tempLoopIndex = local;
		views.mustUpdateScore = true;
	}
	else if (address == "/seq" && numArgs > 0) {
		// LiveLily's sequencer starts or stops (see Views::playing())
		bool playing = argBool(m, 0);
		views.externallyPlaying = playing;
		if (!playing) {
			clock.stop();
			// the clicks scheduled and not played yet (e.g. with \score.stopnow), while the click track stays on
			if (session.sharedData.clickTrack.isOn()) {
				session.sharedData.clickTrack.setOn(false);
				session.sharedData.clickTrack.setOn(true);
			}
			views.view.beatViz = false;
			countdown = countdownLeft = 0;
		}
	}
	else if (address == "/thisloopndx" && numArgs > 0) {
		// the place of the bar that plays in its loop
		playingBar = m.getArgAsInt32(0);
		if (!clockShowsBeat()) session.sharedData.thisBarIndex = playingBar;
	}
	else if (address == "/beatinfo" && numArgs > 1) {
		// a beat, with how its pulse fades (steps per millisecond, and when it starts to)
		if (!clockShowsBeat()) views.beat(Clock::millis(), argFloat(m, 0), (uint64_t)argFloat(m, 1));
	}
	else if (address == "/scorerate" && numArgs > 0) {
		// the rate LiveLily plays the score at, when it follows a performer (see \score.follow), which the clock predicts the beats at
		clock.setRate(argFloat(m, 0));
	}
	else if (address == "/beat" && numArgs > 0) {
		int meterBeat = m.getArgAsInt32(0);
		// with the click track on, the clock clicks and shows the beats, and the message keeps it in phase (see PartClock)
		if (session.sharedData.clickTrack.isOn()) clock.beatArrived(meterBeat, arrivalUs, playingLoop, playingBar, countdownLeft);
		else session.sharedData.beatCounter = meterBeat;
	}
	else if (address == "/brightness" && numArgs > 0) {
		// the brightness of the part, in percent (see \instname.brightness in LiveLily)
		brightnessCoeff = (float)std::clamp((int)argFloat(m, 0), 0, 100) / 100.0f;
	}
	else if (address == "/stop") {
		// LiveLily stops at the end of the bar that plays
		clock.stopAtBarEnd();
	}
	else if (address == "/command" && numArgs > 1) {
		runCommand(m);
	}
	else if (address == "/countdown" && numArgs > 0) {
		countdownLeft = std::max(0, m.getArgAsInt32(0));
		if (!clockShowsBeat()) countdown = countdownLeft;
	}
	else if (address == "/nocountdown") {
		countdownLeft = 0;
		if (!clockShowsBeat()) countdown = 0;
	}
	else if (address == "/beatcolor" && numArgs > 0) {
		// the pulse of the beat turns cyan while the last line of the loop plays, once another loop has been called, or doesn't
		// (\instname.beatcolor change or keep in LiveLily, see Views::cyanPulseOnUpdate)
		views.cyanPulseOnUpdate = argBool(m, 0);
	}
	else if (address == "/rhythm" && numArgs > 0) {
		// an instrument of the part is a rhythm staff (see \instname rhythm in LiveLily), whose bars are durations without notes
		std::string name = withoutBackslash(m.getArgAsString(0));
		if (std::find(instruments.begin(), instruments.end(), name) != instruments.end()) parse({"\\" + name + " rhythm"});
	}
	else if (address == "/finish" && numArgs > 0) {
		// the end of the score (see \finish), drawn at the end of the loop
		for (auto& inst : session.sharedData.instruments) inst.second.setScoreEnd(argBool(m, 0));
	}
	else if (address == "/group" && numArgs > 1) {
		std::string line = "\\group";
		for (size_t i = 0; i < numArgs; i++) line += " \\" + withoutBackslash(m.getArgAsString(i));
		parse({line});
	}
	else if (address == "/size" && numArgs > 0) {
		// the distance of the lines of the staves
		views.changeScoreSize((int)std::lround(argFloat(m, 0) - views.view.staffLinesDist));
	}
	else if (address == "/numbars" && numArgs > 0) {
		views.scoreViewCommand({"numbars", std::to_string((int)argFloat(m, 0))});
	}
	else if (address == "/accoffset" && numArgs > 0) {
		for (auto& inst : session.sharedData.instruments) inst.second.setAccidentalsOffsetCoef(argFloat(m, 0));
	}
	else if (address == "/scorechange" && numArgs > 0) {
		views.scoreChangeOnLastBar = argBool(m, 0);
	}
	else if (address == "/scorebelow" && numArgs > 0) {
		// \instname.update below: the bars that play at the top, and what comes after them below them (see Views::scoreBelow)
		// in two rows, each in half of the window, so the staves are placed again
		bool below = argBool(m, 0);
		if (below != views.scoreBelow) {
			views.scoreBelow = below;
			views.calculateStaffPositions(session.getLastBarIndex(), true);
		}
	}
	else if (address == "/fullscreen" && numArgs > 0) {
		if (onFullscreen) onFullscreen(argBool(m, 0));
	}
	else if (address == "/cursor" && numArgs > 0) {
		if (onCursor) onCursor(argBool(m, 0));
	}
	else if (address == "/exit") {
		if (onQuit) onQuit();
	}
	// /time is in the lines of the bars
}
