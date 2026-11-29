#include "part_app.h"
#include "canvas.h"
#include "color.h"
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
void PartApp::setup(int width, int height, int port, const std::string& resources)
{
	session.frontend = this;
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
	receiver = makeOscReceiver();
	if (!receiver->setup(port)) std::cerr << "LiveLily-part: can't listen to port " << port << std::endl;
}

//--------------------------------------------------------------
void PartApp::update()
{
	if (!receiver) return;
	OscMessage m;
	while (receiver->hasWaitingMessages()) {
		if (receiver->getNextMessage(m)) handle(m);
	}
}

//--------------------------------------------------------------
void PartApp::draw()
{
	views.drawScore();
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
	// a part has no panes to show the messages of the lines in, so its warnings and errors go to the error stream
	if (errorCode >= 2) std::cerr << "LiveLily-part: " << (errorCode == 3 ? "error" : "warning") << " in line " << (line + 1) << ": " << text << std::endl;
}

//--------------------------------------------------------------
void PartApp::parse(const std::vector<std::string>& lines)
{
	std::vector<std::pair<int, std::string>> numbered;
	for (size_t i = 0; i < lines.size(); i++) numbered.push_back({(int)i, lines[i]});
	session.parseLines(numbered, (int)lines.size(), false);
}

//--------------------------------------------------------------
void PartApp::handle(const OscMessage& m)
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
				std::cerr << "LiveLily-part: loop " << name << " has a bar that hasn't come" << std::endl;
				return;
			}
			line += " \\" + bar->second;
		}
		parse({line + " }"});
	}
	else if (address == "/loopndx" && numArgs > 0) {
		// the loop that plays, called as LiveLily calls it, once (LiveLily may send it more than once)
		auto name = loopNames.find(m.getArgAsInt32(0));
		if (name == loopNames.end()) return;
		auto local = session.sharedData.loopsIndexes.find("\\" + name->second);
		if (local == session.sharedData.loopsIndexes.end() || local->second == session.sharedData.loopIndex) return;
		parse({"\\" + name->second});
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
	else if (address == "/fullscreen" && numArgs > 0) {
		if (onFullscreen) onFullscreen(argBool(m, 0));
	}
	else if (address == "/cursor" && numArgs > 0) {
		if (onCursor) onCursor(argBool(m, 0));
	}
	else if (address == "/exit") {
		if (onQuit) onQuit();
	}
	// the playback (/seq, /beatinfo, /beat, /thisloopndx, /update, /countdown) is step 5 (see doc/migration_inventory.md)
	// and /time is in the lines of the bars
}
