#include "part_clock.h"
#include <algorithm>
#include <cstdlib>

namespace {
// how many of the latest offsets of the messages the clock follows, and how many of the beats shown it keeps to match them with
constexpr size_t numOffsets = 8;
constexpr size_t numPast = 16;
}

//--------------------------------------------------------------
int PartClock::barOf(int loop, int barInLoop)
{
	auto it = data.loopData.find(loop);
	if (it == data.loopData.end() || it->second.empty()) return 0;
	return it->second[(size_t)std::clamp(barInLoop, 0, (int)it->second.size() - 1)];
}

//--------------------------------------------------------------
uint64_t PartClock::beatLengthUs(int loop, int barInLoop)
{
	// a beat of the meter of the bar lasts its tempoMs, as the sequencer plays it (also a beat of the countdown, in the first bar)
	// at the rate LiveLily plays the score at (see setRate())
	auto it = data.tempoMs.find(barOf(loop, barInLoop));
	double ms = (it != data.tempoMs.end() && it->second > 0 ? it->second : 500.0);
	return std::max<uint64_t>(1000, (uint64_t)(ms * 1000.0 / rate));
}

//--------------------------------------------------------------
bool PartClock::pulsed(int bar, int meterBeat)
{
	// every beat, or with \beatat, the first beats of its values (e.g. 3 and 2 in 5/8 pulse on the first and the fourth beat)
	auto different = data.beatAtDifferentThanDivisor.find(bar);
	auto values = data.beatAtValues.find(bar);
	if (different == data.beatAtDifferentThanDivisor.end() || !different->second || values == data.beatAtValues.end() || values->second.empty()) return true;
	int position = 0;
	size_t index = 0;
	while (position < meterBeat) {
		position += std::max(1, values->second[index % values->second.size()]);
		index++;
	}
	return position == meterBeat;
}

//--------------------------------------------------------------
PartClock::Beat PartClock::nextBeat(const Beat& beat)
{
	Beat next = beat;
	next.clicked = next.shown = false;
	next.timeUs = beat.timeUs + beatLengthUs(beat.loop, beat.barInLoop);
	if (beat.meterBeat < 0) {
		// the countdown, and then the first beat of the bar it counts in
		if (beat.countdownLeft > 0) {
			next.countdownLeft = beat.countdownLeft - 1;
			next.pulse = true;
			return next;
		}
		next.meterBeat = 0;
		next.countdownLeft = 0;
		next.pulse = pulsed(barOf(next.loop, next.barInLoop), 0);
		return next;
	}
	auto numerator = data.numerator.find(barOf(beat.loop, beat.barInLoop));
	int beatsInBar = (numerator != data.numerator.end() && numerator->second > 0 ? numerator->second : 4);
	if (beat.meterBeat + 1 < beatsInBar) {
		next.meterBeat = beat.meterBeat + 1;
	}
	else {
		// the next bar of the loop, or after its last bar, the loop called while it played (see /update), as the sequencer does
		next.meterBeat = 0;
		auto loop = data.loopData.find(beat.loop);
		int loopSize = (loop != data.loopData.end() ? (int)loop->second.size() : 1);
		if (beat.barInLoop + 1 < loopSize) {
			next.barInLoop = beat.barInLoop + 1;
		}
		else {
			next.barInLoop = 0;
			auto coming = data.loopData.find(data.tempLoopIndex);
			if (data.tempLoopIndex != beat.loop && coming != data.loopData.end() && !coming->second.empty()) next.loop = data.tempLoopIndex;
		}
	}
	next.pulse = pulsed(barOf(next.loop, next.barInLoop), next.meterBeat);
	return next;
}

//--------------------------------------------------------------
void PartClock::shift(int64_t us)
{
	for (Beat& beat : coming) {
		if (!beat.clicked) beat.timeUs = (uint64_t)((int64_t)beat.timeUs + us);
	}
	for (Beat& beat : past) beat.timeUs = (uint64_t)((int64_t)beat.timeUs + us);
	last.timeUs = (uint64_t)((int64_t)last.timeUs + us);
}

//--------------------------------------------------------------
void PartClock::beatArrived(int meterBeat, uint64_t timeUs, int loop, int barInLoop, int countdownLeft)
{
	if (running) {
		// the beat it predicted that the message is of: the nearest one of the same beat of the meter, less than half a beat away
		const Beat* match = nullptr;
		int64_t matchOffset = 0;
		auto consider = [&](const Beat& beat) {
			if (beat.meterBeat != meterBeat) return;
			int64_t offset = (int64_t)timeUs - (int64_t)beat.timeUs;
			if (std::llabs(offset) * 2 >= (int64_t)beatLengthUs(beat.loop, beat.barInLoop)) return;
			if (match == nullptr || std::llabs(offset) < std::llabs(matchOffset)) {
				match = &beat;
				matchOffset = offset;
			}
		};
		for (const Beat& beat : past) consider(beat);
		for (const Beat& beat : coming) consider(beat);
		if (match) {
			// the clock follows the earliest of the latest messages, halfway at every message, so a late one doesn't move it
			offsets.push_back(matchOffset);
			if (offsets.size() > numOffsets) offsets.pop_front();
			if (offsets.size() >= 3) {
				int64_t earliest = *std::min_element(offsets.begin(), offsets.end());
				if (std::llabs(earliest) > 200) {
					int64_t correction = earliest / 2;
					shift(correction);
					for (int64_t& offset : offsets) offset -= correction;
				}
			}
			return;
		}
	}
	// the clock starts, or starts again, from the beat of the message
	running = true;
	stopping = ended = false;
	coming.clear();
	past.clear();
	offsets.clear();
	Beat beat;
	beat.timeUs = timeUs;
	beat.loop = loop;
	beat.barInLoop = barInLoop;
	beat.meterBeat = meterBeat;
	beat.countdownLeft = (meterBeat < 0 ? std::max(0, countdownLeft - 1) : 0);
	beat.pulse = (meterBeat < 0 || pulsed(barOf(loop, barInLoop), meterBeat));
	coming.push_back(beat);
	last = beat;
}

//--------------------------------------------------------------
void PartClock::setRate(double newRate)
{
	if (newRate <= 0 || newRate == rate) return;
	rate = newRate;
	// the beats predicted and not clicked yet come at the new rate, from the beat before them
	for (size_t i = 1; i < coming.size(); i++) {
		if (coming[i].clicked) continue;
		coming[i].timeUs = coming[i-1].timeUs + beatLengthUs(coming[i-1].loop, coming[i-1].barInLoop);
	}
	if (!coming.empty()) last = coming.back();
}

//--------------------------------------------------------------
void PartClock::stop()
{
	running = false;
	stopping = ended = false;
	coming.clear();
	past.clear();
	offsets.clear();
}

//--------------------------------------------------------------
void PartClock::advance(uint64_t nowUs, uint64_t lookaheadUs, const std::function<void(const Beat&)>& onClick,
		const std::function<void(const Beat&)>& onShow)
{
	if (!running) return;
	while (!ended && last.timeUs <= nowUs + lookaheadUs) {
		Beat next = nextBeat(last);
		// no beat after the bar that plays, when LiveLily stops at its end
		if (stopping && last.meterBeat >= 0 && next.meterBeat == 0) {
			ended = true;
			break;
		}
		last = next;
		coming.push_back(last);
	}
	for (Beat& beat : coming) {
		if (!beat.clicked && beat.timeUs <= nowUs + lookaheadUs) {
			onClick(beat);
			beat.clicked = true;
		}
	}
	while (!coming.empty() && coming.front().timeUs <= nowUs) {
		Beat beat = coming.front();
		coming.pop_front();
		if (!beat.shown) onShow(beat);
		beat.shown = true;
		past.push_back(beat);
		if (past.size() > numPast) past.pop_front();
	}
}
